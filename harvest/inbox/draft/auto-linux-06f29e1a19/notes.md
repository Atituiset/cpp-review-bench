# auto-linux-06f29e1a19

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#41fdcfc029eaeaee9e7ef2516544ad487110416e](https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 43 |
| 编译错误数（gcc syntax-only） | 27（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #41fdcfc029eaeaee9e7ef2516544ad487110416e (https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 41fdcfc029eaeaee9e7ef2516544ad487110416e Merge tag 'dmaengine-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/vkoul/dmaengine :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -154,6 +154,8 @@ struct dw_edma {
 	const struct dw_edma_core_ops	*core;
 };
 
+#include "dw-edma-trace.h"
+
 typedef void (*dw_edma_handler_t)(struct dw_edma_chan *chan,
 				  unsigned int events);
 
@@ -163,6 +165,7 @@ struct dw_edma_core_ops {
 	int (*ch_quiesce)(struct dw_edma_chan *chan);
 	u16 (*ch_count)(struct dw_edma *dw, enum dw_edma_dir dir);
 	enum dma_status (*ch_status)(struct dw_edma_chan *chan);
+	u32 (*ch_transfer_size)(struct dw_edma_chan *chan);
 	irqreturn_t (*handle_int)(struct dw_edma_irq *dw_irq, enum dw_edma_dir dir,
 				  dw_edma_handler_t handler);
 	void (*non_ll_start)(struct dw_edma_chan *chan, struct dw_edma_burst *child);
@@ -262,6 +265,11 @@ enum dma_status dw_edma_core_ch_status(struct dw_edma_chan *chan)
 	return chan->dw->core->ch_status(chan);
 }
 
+static inline u32 dw_edma_core_ch_transfer_size(struct dw_edma_chan *chan)
+{
+	return chan->dw->core->ch_transfer_size(chan);
+}
+
 static inline irqreturn_t
 dw_edma_core_handle_int(struct dw_edma_irq *dw_irq, enum dw_edma_dir dir,
 			dw_edma_handler_t handler)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`ch_status`
- 外部函数：`dma_status`
- 外部函数：`handle_int`
- 外部函数：`int`
- 外部函数：`irqreturn_t`
- 外部函数：`resource_size_t`
- 外部函数：`u16`
- 外部函数：`void`
- 大写宏：`DECLARE_BITMAP`
- 大写宏：`DMA`
- 大写宏：`EDMA_DIR_READ`
- 大写宏：`EDMA_DIR_WRITE`
- 大写宏：`EDMA_REQ_NONE`
- 大写宏：`EDMA_REQ_PAUSE`
- 大写宏：`EDMA_REQ_STOP`
- 大写宏：`EDMA_ST_BUSY`
- 大写宏：`EDMA_ST_IDLE`
- 大写宏：`EDMA_ST_PAUSE`
- 大写宏：`HDMA_MAX_RD_CH`
- 大写宏：`HDMA_MAX_WR_CH`
- 大写宏：`WQ_HIGHPRI`
- 大写宏：`WQ_UNBOUND`
- 外部类型：`CPUs`
- 外部类型：`Data`
- 外部类型：`Entries`
- 外部类型：`Linked`
- 外部类型：`New`
- 外部类型：`Protect`
- 外部类型：`Software`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`atomic_t`
- 外部类型：`dma_device`
- 外部类型：`dma_slave_config`
- 外部类型：`dma_status`
- 外部类型：`dw_edma_ch_irq_mode`
- 外部类型：`dw_edma_chip`
- 外部类型：`dw_edma_handler_t`
- 外部类型：`dw_edma_region`
- 外部类型：`irqreturn_t`
- 外部类型：`msi_msg`
- 外部类型：`raw_spinlock_t`
- 外部类型：`virt_dma_chan`
- 外部类型：`work_struct`
- 外部类型：`workqueue_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-06f29e1a19` → 本草稿移入 `cases/defect/auto-linux-06f29e1a19/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
