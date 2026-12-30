# auto-linux-b56030ef12

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#41fdcfc029eaeaee9e7ef2516544ad487110416e](https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 100 |
| 编译错误数（gcc syntax-only） | 86（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #41fdcfc029eaeaee9e7ef2516544ad487110416e (https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 202；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 41fdcfc029eaeaee9e7ef2516544ad487110416e Merge tag 'dmaengine-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/vkoul/dmaengine :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -53,13 +53,6 @@ dw_edma_alloc_desc(struct dw_edma_chan *chan, size_t nburst)
 {
 	struct dw_edma_desc *desc;
 
-	/*
-	 * For now, a descriptor that does not fit would stall the channel
-	 * forever: reject it up front.
-	 */
-	if (!chan->non_ll && nburst > chan->ll_max - 1)
-		return NULL;
-
 	desc = kzalloc_flex(*desc, burst, nburst, GFP_NOWAIT);
 	if (unlikely(!desc))
 		return NULL;
@@ -107,10 +100,33 @@ static void dw_hdma_set_callback_result(struct virt_dma_desc *vd,
 	res->residue = residue;
 }
 
+/* Must be called with vc.lock held. */
+static void dw_edma_complete_vdesc(struct virt_dma_desc *vd,
+				   enum dmaengine_tx_result result)
+{
+	dw_hdma_set_callback_result(vd, result);
+	list_del(&vd->node);
+	vchan_cookie_complete(vd);
+}
+
 static void dw_edma_core_reset_ll(struct dw_edma_chan *chan)
 {
+	struct virt_dma_desc *vd, *tmp;
 	u32 i;
 
+	/*
+	 * We cannot tell which pending entries completed before the reset.
+	 * Abort their descriptors to avoid repeating a transfer.
+	 */
+	list_for_each_entry_safe(vd, tmp, &chan->vc.desc_issued, node) {
+		struct dw_edma_desc *desc = vd2dw_edma_desc(vd);
+
+		if (desc->start_burst == desc->done_burst)
+			continue;
+
+		dw_edma_complete_vdesc(vd, DMA_TRANS_ABORTED);
+	}
+
 	chan->ll_head = 0;
 	chan->ll_done = 0;
 	/* Drop stale CB bits before reusing the circular LL ring. */
@@ -146,6 +162,110 @@ static bool dw_edma_ll_pending(struct dw_edma_chan *chan)
 	return chan->ll_head != chan->ll_done;
 }
 
+static bool dw_edma_ll_stopped(struct dw_edma_chan *chan)
+{
+	return dw_edma_core_ch_status(chan) == DMA_COMPLETE &&
+	       !dw_edma_core_ch_transfer_size(chan);
+}
+
+static int dw_edma_ll_read_idx(struct dw_edma_chan *chan, bool *stopped)
+{
+	int idx;
+
+	/* Sample LLP first in case the engine starts between the reads. */
+	idx = dw_edma_core_ll_cur_idx(chan);
+	*stopped = dw_edma_ll_stopped(chan);
+	if (*stopped) {
+		/*
+		 * Re-read once to catch the final LLP if the channel remains
+		 * stopped. If it restarts, later interrupts will report
+		 * further progress.
+		 */
+		idx = dw_edma_core_ll_cur_idx(chan);
+		*stopped = dw_edma_ll_stopped(chan);
+	}
+
+	return idx;
+}
+
+/* Return the first entry we cannot reclaim yet. */
+static int dw_edma_ll_boundary(struct dw_edma_chan *chan, int idx,
+			       bool stopped)
+{
+	if (idx < 0 || (u32)idx > chan->ll_max)
+		return -EINVAL;
+
+	/* After a stop, LLP points past the completed entries. */
+	if (stopped)
+		return idx == chan->ll_max ? 0 : idx;
+
+	/*
+	 * DMA_LLP can advance before payload completion. Keep the boundary
+	 * one entry behind it, wrapping at the start of the ring.
+	 */
+	return (idx + chan->ll_max - 1) % chan->ll_max;
+}
+
+static bool dw_edma_ll_drained(struct dw_edma_chan *chan)
+{
+	bool stopped;
+	int idx;
+
+	idx = dw_edma_ll_read_idx(chan, &stopped);
+	idx = dw_edma_ll_boundary(chan, idx, true);
+
+	return stopped && idx >= 0 && (u32)idx == chan->ll_head;
+}
+
+static void dw_edma_ll_consume(struct dw_edma_chan *chan, int idx,
+			       bool stopped)
+{
+	struct virt_dma_desc *vd, *_vd;
+	u32 done, used;
+
+	lockdep_assert_held(&chan->vc.lock);
+
+	idx = dw_edma_ll_boundary(chan, idx, stopped);
+	if (idx < 0)
+		return;
+
+	done = dw_edma_core_get_ll_dist(chan, chan->ll_done, idx);
+	used = dw_edma_core_get_used_num(chan);
+
+	if (!done || done > used)
+		return;
+
+	/*
+	 * LLP may still point to the first pending entry. Subtracting one
+	 * can wrap the index and falsely mark all pending entries complete.
+	 * Reclaim them all only after the channel has stopped.
+	 */
+	if (!stopped && done == used)
+		return;
+
+	chan->ll_done = idx;
+
+	/* Match reclaimed entries to descriptors in issue order. */
+	list_for_each_entry_safe(vd, _vd, &chan->vc.desc_issued, node) {
+		struct dw_edma_desc *desc = vd2dw_edma_desc(vd);
+		u32 consumed = min_t(u32, done,
+				     desc->start_burst - desc->done_burst);
+
+		if (!consumed)
+			break;
+
+		desc->done_burst += consumed;
+		done -= consumed;
+		i
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`container_of`
- 外部函数：`dchan2dw_edma_chan`
- 外部函数：`dw_edma_core_ch_status`
- 外部函数：`dw_edma_core_do_ch_doorbell`
- 外部函数：`dw_edma_terminate_vdesc_list`
- 外部函数：`kzalloc_flex`
- 外部函数：`list_for_each_entry_safe`
- 外部函数：`non_ll_start`
- 外部函数：`pci_address`
- 外部函数：`readl`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`unlikely`
- 外部函数：`vchan_issue_pending`
- 外部函数：`vchan_next_desc`
- 大写宏：`BUSY`
- 大写宏：`DMA_COMPLETE`
- 大写宏：`DMA_TRANS_NOERROR`
- 大写宏：`DW_EDMA_CHIP_LOCAL`
- 大写宏：`EDMA_REQ_NONE`
- 大写宏：`EDMA_REQ_STOP`
- 大写宏：`EDMA_ST_BUSY`
- 大写宏：`EDMA_ST_IDLE`
- 大写宏：`EPERM`
- 大写宏：`GFP_NOWAIT`
- 大写宏：`NULL`
- 外部类型：`Complete`
- 外部类型：`Completing`
- 外部类型：`Cookies`
- 外部类型：`Drop`
- 外部类型：`For`
- 外部类型：`Preserve`
- 外部类型：`Remote`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`dma_chan`
- 外部类型：`dma_slave_caps`
- 外部类型：`dma_slave_config`
- 外部类型：`dmaengine_result`
- 外部类型：`dmaengine_tx_result`
- 外部类型：`dw_edma_chan`
- 外部类型：`dw_edma_chip`
- 外部类型：`dw_edma_desc`
- 外部类型：`dw_edma_request`
- 外部类型：`list_head`
- 外部类型：`phys_addr_t`
- 外部类型：`size_t`
- 外部类型：`virt_dma_desc`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-b56030ef12` → 本草稿移入 `cases/defect/auto-linux-b56030ef12/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
