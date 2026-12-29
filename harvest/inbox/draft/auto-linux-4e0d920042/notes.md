# auto-linux-4e0d920042

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#8561eff870a7fdd00d8b29d410dcc2ec6ec08221](https://github.com/torvalds/linux/commit/8561eff870a7fdd00d8b29d410dcc2ec6ec08221) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 69 |
| 编译错误数（gcc syntax-only） | 23（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8561eff870a7fdd00d8b29d410dcc2ec6ec08221 (https://github.com/torvalds/linux/commit/8561eff870a7fdd00d8b29d410dcc2ec6ec08221)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1355；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8561eff870a7fdd00d8b29d410dcc2ec6ec08221 Merge tag 'usb-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/gregkh/usb :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1036,13 +1036,20 @@ void nhi_interrupt_work(struct work_struct *work)
 	/*
 	 * Starting at REG_RING_NOTIFY_BASE there are three status bitfields
 	 * (TX, RX, RX overflow). We iterate over the bits and read a new
-	 * dwords as required. The registers are cleared on read.
+	 * dwords as required. The registers are cleared on read, unless
+	 * auto-clear is disabled, in which case the bits that were set have
+	 * to be written back to REG_RING_INT_CLEAR.
 	 */
 	for (bit = 0; bit < 3 * nhi->hop_count; bit++) {
-		if (bit % 32 == 0)
+		if (bit % 32 == 0) {
 			value = ioread32(nhi->iobase
 					 + REG_RING_NOTIFY_BASE
 					 + 4 * (bit / 32));
+			if (!(nhi->quirks & QUIRK_AUTO_CLEAR_INT))
+				iowrite32(value, nhi->iobase
+					  + REG_RING_INT_CLEAR
+					  + 4 * (bit / 32));
+		}
 		if (++hop == nhi->hop_count) {
 			hop = 0;
 			type++;
@@ -1139,9 +1146,8 @@ static int nhi_poweroff_noirq(struct device *dev)
 	return __nhi_suspend_noirq(dev, wakeup);
 }
 
-static int nhi_resume_noirq(struct device *dev)
+static int __nhi_resume_noirq(struct tb *tb, bool hibernate)
 {
-	struct tb *tb = dev_get_drvdata(dev);
 	struct tb_nhi *nhi = tb->nhi;
 	int ret;
 
@@ -1158,7 +1164,17 @@ static int nhi_resume_noirq(struct device *dev)
 			return ret;
 	}
 
-	return tb_domain_resume_noirq(tb);
+	return tb_domain_resume_noirq(tb, hibernate);
+}
+
+static int nhi_resume_noirq(struct device *dev)
+{
+	return __nhi_resume_noirq(dev_get_drvdata(dev), false);
+}
+
+static int nhi_restore_noirq(struct device *dev)
+{
+	return __nhi_resume_noirq(dev_get_drvdata(dev), true);
 }
 
 static int nhi_suspend(struct device *dev)
@@ -1318,6 +1334,10 @@ int nhi_probe(struct tb_nhi *nhi)
 	if (!nhi->ops->init_interrupts)
 		return dev_err_probe(dev, -EINVAL, "missing required NHI ops\n");
 
+	res = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
+	if (res)
+		return dev_err_probe(dev, res, "failed to set DMA mask\n");
+
 	nhi->hop_count = ioread32(nhi->iobase + REG_CAPS) & 0x3ff;
 	dev_dbg(dev, "total paths: %d\n", nhi->hop_count);
 
@@ -1328,6 +1348,8 @@ int nhi_probe(struct tb_nhi *nhi)
 	if (!nhi->tx_rings || !nhi->rx_rings || !nhi->interrupt_mask)
 		return -ENOMEM;
 
+	spin_lock_init(&nhi->lock);
+
 	nhi_reset(nhi);
 
 	/* In case someone left them on. */
@@ -1337,24 +1359,22 @@ int nhi_probe(struct tb_nhi *nhi)
 	if (res)
 		return dev_err_probe(dev, res, "cannot enable interrupts, aborting\n");
 
-	spin_lock_init(&nhi->lock);
-
-	res = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
-	if (res)
-		return dev_err_probe(dev, res, "failed to set DMA mask\n");
-
 	if (nhi->ops->init) {
 		res = nhi->ops->init(nhi);
-		if (res)
-			return dev_err_probe(dev, res, "NHI specific init failed\n");
+		if (res) {
+			dev_err_probe(dev, res, "NHI specific init failed\n");
+			goto err;
+		}
 	}
 
 	init_completion(&nhi->domain_released);
 
 	tb = nhi_select_cm(nhi);
-	if (!tb)
-		return dev_err_probe(dev, -ENODEV,
-			"failed to determine connection manager, aborting\n");
+	if (!tb) {
+		res = dev_err_probe(dev, -ENODEV,
+				    "failed to determine connection manager, aborting\n");
+		goto err;
+	}
 
 	dev_dbg(dev, "NHI initialized, starting thunderbolt\n");
 
@@ -1368,8 +1388,8 @@ int nhi_probe(struct tb_nhi *nhi)
 		 */
 		tb_domain_put(tb);
 		wait_for_completion(&nhi->domain_released);
-		nhi_shutdown(nhi);
-		return dev_err_probe(dev, res, "failed to add domain\n");
+		dev_err_probe(dev, res, "failed to add domain\n");
+		goto err;
 	}
 	dev_set_drvdata(dev, tb);
 
@@ -1381,6 +1401,10 @@ int nhi_probe(struct tb_nhi *nhi)
 	pm_runtime_put_autosuspend(dev);
 
 	return 0;
+
+err:
+	nhi_shutdown(nhi);
+	return res;
 }
 
 /*
@@ -1396,7 +1420,7 @@ const struct dev_pm_ops nhi_pm_ops = {
 					    * pci-tunnels stay alive.
 					    */
 	.thaw_noirq = nhi_thaw_noirq,
-	.restore_noirq = nhi_resume_noirq,
+	.restore_noirq = nhi_restore_noirq,
 	.suspend = nhi_suspend,
 	.poweroff_noirq = nhi_poweroff_noirq,
 	.poweroff = nhi_suspend,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`add_links`
- 外部函数：`dev_WARN`
- 外部函数：`dev_dbg`
- 外部函数：`dev_err_probe`
- 外部函数：`dev_get_drvdata`
- 外部函数：`dev_warn`
- 外部函数：`device_may_wakeup`
- 外部函数：`device_property_read_u8`
- 外部函数：`dma_set_mask_and_coherent`
- 外部函数：`icm_probe`
- 外部函数：`init`
- 外部函数：`init_completion`
- 外部函数：`ioread32`
- 外部函数：`iowrite32`
- 外部函数：`ktime_add_ms`
- 外部函数：`ktime_before`
- 外部函数：`ktime_get`
- 外部函数：`msleep`
- 外部函数：`running`
- 外部函数：`shutdown`
- 外部函数：`spin_lock_init`
- 外部函数：`suspend_noirq`
- 外部函数：`tb_acpi_add_links`
- 外部函数：`tb_acpi_is_native`
- 外部函数：`tb_domain_put`
- 外部函数：`tb_domain_resume_noirq`
- 外部函数：`tb_domain_suspend`
- 外部函数：`tb_domain_suspend_noirq`
- 外部函数：`tb_domain_thaw_noirq`
- 外部函数：`tb_probe`
- 外部函数：`usleep_range`
- 大写宏：`BIOS`
- 大写宏：`DMA`
- 大写宏：`DMA_BIT_MASK`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`FIELD_GET`
- 大写宏：`NHI`
- 大写宏：`NULL`
- 大写宏：`QUIRK_AUTO_CLEAR_INT`
- 大写宏：`REG_CAPS`
- 大写宏：`REG_CAPS_VERSION_2`
- 大写宏：`REG_CAPS_VERSION_MASK`
- 大写宏：`REG_RESET`
- 大写宏：`REG_RESET_HRR`
- 大写宏：`REG_RING_INTERRUPT_BASE`
- 大写宏：`REG_RING_INTERRUPT_MASK_CLEAR_BASE`
- 大写宏：`REG_RING_INT_CLEAR`
- 大写宏：`REG_RING_NOTIFY_BASE`
- 大写宏：`RING_INTERRUPT_REG_COUNT`
- 大写宏：`RING_NOTIFY_REG_COUNT`
- 大写宏：`USB4`
- 大写宏：`WAKE_SUPPORTED`
- 外部类型：`Device`
- 外部类型：`Either`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Reset`
- 外部类型：`Starting`
- 外部类型：`The`
- 外部类型：`Use`
- 外部类型：`We`
- 外部类型：`device`
- 外部类型：`ktime_t`
- 外部类型：`tb`
- 外部类型：`tb_nhi`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-4e0d920042` → 本草稿移入 `cases/defect/auto-linux-4e0d920042/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
