# auto-linux-3096d17735

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#204d9a62039b78714199e4e77b03d07618af1f3e](https://github.com/torvalds/linux/commit/204d9a62039b78714199e4e77b03d07618af1f3e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 103 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #204d9a62039b78714199e4e77b03d07618af1f3e (https://github.com/torvalds/linux/commit/204d9a62039b78714199e4e77b03d07618af1f3e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 3592；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 204d9a62039b78714199e4e77b03d07618af1f3e Merge tag 'liveupdate-v7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/liveupdate/linux :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -35,6 +35,8 @@
 #include <linux/aer.h>
 #include <linux/bitfield.h>
 #include <linux/suspend.h>
+
+#include "liveupdate.h"
 #include "pci.h"
 
 DEFINE_MUTEX(pci_slot_mutex);
@@ -1021,6 +1023,153 @@ static void pci_std_enable_acs(struct pci_dev *dev, struct pci_acs *caps)
 		caps->ctrl |= (dev->acs_capabilities & PCI_ACS_TB);
 }
 
+/*
+ * Layout of the ACS save buffer. @ecv holds the ACS Egress Control Vector, if
+ * implemented, and is sized by pci_allocate_acs_save_buffer().
+ */
+struct pci_acs_saved_state {
+	u16 ctrl;
+	u32 ecv[];
+};
+
+/*
+ * Return the number of DWORDs in the ACS Egress Control Vector, or 0 if the
+ * device does not implement P2P Egress Control. The Egress Control Vector
+ * Size is HwInit, so it is read directly from the ACS Capability register.
+ */
+static unsigned int pci_acs_ecv_dwords(struct pci_dev *dev, int pos)
+{
+	unsigned int bits;
+	u16 cap;
+	u8 size;
+
+	pci_read_config_word(dev, pos + PCI_ACS_CAP, &cap);
+	if (!(cap & PCI_ACS_EC))
+		return 0;
+
+	/* An Egress Control Vector Size of 0 means 256 bits */
+	pci_read_config_byte(dev, pos + PCI_ACS_EGRESS_BITS, &size);
+	bits = size ?: 256;
+
+	return DIV_ROUND_UP(bits, 32);
+}
+
+/*
+ * Return the number of Egress Control Vector DWORDs held in @save_state, as
+ * sized by pci_allocate_acs_save_buffer().
+ */
+static unsigned int
+pci_acs_saved_ecv_dwords(struct pci_cap_saved_state *save_state)
+{
+	return (save_state->cap.size -
+		offsetof(struct pci_acs_saved_state, ecv)) / sizeof(u32);
+}
+
+static void pci_allocate_acs_save_buffer(struct pci_dev *dev)
+{
+	size_t size;
+	int pos;
+
+	/*
+	 * Devices that rely on device-specific quirks to enable an ACS
+	 * equivalent keep that configuration outside of the ACS Control
+	 * register, so they are configured from scratch on restore.
+	 *
+	 * The exception is devices preserved across a Live Update. The
+	 * previous kernel refuses to preserve devices that need such a quirk,
+	 * so a quirk can only match here if the previous kernel did not apply
+	 * it (e.g. the quirk is new in this kernel). The previous kernel then
+	 * programmed the standard ACS Control register, so save it to keep
+	 * the adopted controls across resets.
+	 */
+	if (pci_need_dev_specific_enable_acs(dev) &&
+	    !pci_liveupdate_was_incoming(dev))
+		return;
+
+	/* dev->acs_cap is not set yet, pci_acs_init() runs later */
+	pos = pci_find_ext_capability(dev, PCI_EXT_CAP_ID_ACS);
+	if (!pos)
+		return;
+
+	size = struct_size_t(struct pci_acs_saved_state, ecv,
+			     pci_acs_ecv_dwords(dev, pos));
+	if (pci_add_ext_cap_save_buffer(dev, PCI_EXT_CAP_ID_ACS, size))
+		pci_err(dev, "unable to allocate suspend buffer for ACS\n");
+}
+
+/**
+ * pci_save_acs_state - save the ACS Control register and Egress Control Vector
+ * @dev: the PCI device
+ *
+ * Record the ACS configuration currently programmed in hardware so that
+ * pci_restore_acs_state() can reapply it after a reset.
+ */
+static void pci_save_acs_state(struct pci_dev *dev)
+{
+	struct pci_cap_saved_state *save_state;
+	struct pci_acs_saved_state *acs;
+	unsigned int i, dwords;
+	int ecv_pos;
+
+	if (!dev->acs_cap)
+		return;
+
+	save_state = pci_find_saved_ext_cap(dev, PCI_EXT_CAP_ID_ACS);
+	if (!save_state)
+		return;
+
+	acs = (struct pci_acs_saved_state *)save_state->cap.data;
+
+	pci_read_config_word(dev, dev->acs_cap + PCI_ACS_CTRL, &acs->ctrl);
+
+	ecv_pos = dev->acs_cap + PCI_ACS_EGRESS_CTL_V;
+	dwords = pci_acs_saved_ecv_dwords(save_state);
+	for (i = 0; i < dwords; i++)
+		pci_read_config_dword(dev, ecv_pos + i * sizeof(u32),
+				      &acs->ecv[i]);
+}
+
+/**
+ * pci_restore_acs_state - restore the ACS Control register and Egress Control
+ *			   Vector
+ * @dev: the PCI device
+ */
+static void pci_restore_acs_state(struct pci_dev *dev)
+{
+	struct pci_cap_saved_state *save_state = NULL;
+	struct pci_acs_saved_state *acs;
+	unsigned int i, dwords;
+	int ecv_pos;
+
+	if (dev->acs_cap)
+		save_state = pci_find_saved_ext_cap(dev, PCI_EXT_CAP_ID_ACS);
+
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`device`
- 外部函数：`kfree`
- 外部函数：`kmemdup_nul`
- 外部函数：`pci_allocate_vc_save_buffers`
- 外部函数：`pci_bus_read_config_word`
- 外部函数：`pci_dbg`
- 外部函数：`pci_dev_specific_disable_acs_redir`
- 外部函数：`pci_dev_specific_enable_acs`
- 外部函数：`pci_domain_nr`
- 外部函数：`pci_err`
- 外部函数：`pci_info`
- 外部函数：`pci_is_pcie`
- 外部函数：`pci_read_config_dword`
- 外部函数：`pci_read_config_word`
- 外部函数：`pci_restore_iov_state`
- 外部函数：`pci_restore_msi_state`
- 外部函数：`pci_save_aer_state`
- 外部函数：`pci_save_aspm_l1ss_state`
- 外部函数：`pci_save_dpc_state`
- 外部函数：`pci_save_ltr_state`
- 外部函数：`pci_save_ptm_state`
- 外部函数：`pci_save_tph_state`
- 外部函数：`pci_save_vc_state`
- 外部函数：`pci_upstream_bridge`
- 外部函数：`pci_write_config_word`
- 外部函数：`pcie_capability_read_word`
- 外部函数：`pcie_capability_set_word`
- 外部函数：`pr_warn_once`
- 外部函数：`sscanf`
- 外部函数：`strchrnul`
- 外部函数：`strncmp`
- 外部函数：`strrchr`
- 外部函数：`strstr`
- 大写宏：`ACS`
- 大写宏：`DEFINE_MUTEX`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`EXPORT_SYMBOL`
- 大写宏：`GFP_ATOMIC`
- 大写宏：`IOV`
- 大写宏：`LTR`
- 大写宏：`NULL`
- 大写宏：`P2P`
- 大写宏：`PCI`
- 大写宏：`PCI_ACS_CR`
- 大写宏：`PCI_ACS_CTRL`
- 大写宏：`PCI_ACS_DT`
- 大写宏：`PCI_ACS_EC`
- 大写宏：`PCI_ACS_RR`
- 大写宏：`PCI_ACS_SV`
- 大写宏：`PCI_ACS_TB`
- 大写宏：`PCI_ACS_UF`
- 大写宏：`PCI_CAPABILITY_LIST`
- 大写宏：`PCI_CAP_ID_EXP`
- 大写宏：`PCI_CAP_ID_PCIX`
- 大写宏：`PCI_CB_CAPABILITY_LIST`
- 大写宏：`PCI_CFG_SPACE_SIZE`
- 大写宏：`PCI_DEVFN`
- 大写宏：`PCI_EXP_DEVCAP2_ARI`
- 大写宏：`PCI_EXP_DEVCTL`
- 大写宏：`PCI_EXP_DEVCTL2`
- 大写宏：`PCI_EXP_DEVCTL2_ARI`
- 大写宏：`PCI_EXP_LNKCTL`
- 大写宏：`PCI_EXP_LNKCTL2`
- 大写宏：`PCI_EXP_RTCTL`
- 大写宏：`PCI_EXP_SLTCTL`
- 大写宏：`PCI_EXP_SLTCTL2`
- 大写宏：`PCI_EXT_CAP_ID_ARI`
- 大写宏：`PCI_FIND_NEXT_CAP`
- 大写宏：`PCI_FIND_NEXT_EXT_CAP`
- 大写宏：`PCI_HEADER_TYPE_BRIDGE`
- 大写宏：`PCI_HEADER_TYPE_CARDBUS`
- 大写宏：`PCI_HEADER_TYPE_NORMAL`
- 大写宏：`PCI_STATUS`
- 大写宏：`PCI_STATUS_CAP_LIST`
- 大写宏：`PCI_X_CMD`
- 大写宏：`XXX`
- 外部类型：`Always`
- 外部类型：`Blocking`
- 外部类型：`Bus`
- 外部类型：`Can`
- 外部类型：`Check`
- 外部类型：`Completion`
- 外部类型：`Configured`
- 外部类型：`Device`
- 外部类型：`Enable`
- 外部类型：`End`
- 外部类型：`Flags`
- 外部类型：`For`
- 外部类型：`Forwarding`
- 外部类型：`Found`
- 外部类型：`Function`
- 外部类型：`IDs`
- 外部类型：`If`
- 外部类型：`Ignoring`
- 外部类型：`Invalid`
- 外部类型：`Note`
- 外部类型：`Redirect`
- 外部类型：`Request`
- 外部类型：`Restore`
- 外部类型：`Source`
- 外部类型：`Translation`
- 外部类型：`Trust`
- 外部类型：`Upstream`
- 外部类型：`Validation`
- 外部类型：`pci_bus`
- 外部类型：`pci_cap_saved_state`
- 外部类型：`pci_dev`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-3096d17735` → 本草稿移入 `cases/defect/auto-linux-3096d17735/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
