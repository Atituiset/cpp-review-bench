# auto-linux-387aed0b09

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#cc8191c138b4b85f278c35c57b02201d02684568](https://github.com/torvalds/linux/commit/cc8191c138b4b85f278c35c57b02201d02684568) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 99 |
| 编译错误数（gcc syntax-only） | 33（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #cc8191c138b4b85f278c35c57b02201d02684568 (https://github.com/torvalds/linux/commit/cc8191c138b4b85f278c35c57b02201d02684568)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2166；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT cc8191c138b4b85f278c35c57b02201d02684568 Merge tag 'iommu-updates-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/iommu/linux :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1259,7 +1259,8 @@ void iommu_dma_unmap_phys(struct device *dev, dma_addr_t dma_handle,
 {
 	phys_addr_t phys;
 
-	if (attrs & (DMA_ATTR_MMIO | DMA_ATTR_REQUIRE_COHERENT)) {
+	if ((attrs & (DMA_ATTR_MMIO | DMA_ATTR_REQUIRE_COHERENT)) ||
+	    (dev_is_dma_coherent(dev) && !dev_use_swiotlb(dev, size, dir))) {
 		__iommu_dma_unmap(dev, dma_handle, size);
 		return;
 	}
@@ -1861,6 +1862,19 @@ bool dma_iova_try_alloc(struct device *dev, struct dma_iova_state *state,
 }
 EXPORT_SYMBOL_GPL(dma_iova_try_alloc);
 
+static void __dma_iova_free(struct device *dev, struct dma_iova_state *state,
+		struct iommu_iotlb_gather *gather)
+{
+	struct iommu_domain *domain = iommu_get_dma_domain(dev);
+	struct iommu_dma_cookie *cookie = domain->iova_cookie;
+	struct iova_domain *iovad = &cookie->iovad;
+	size_t iova_start_pad = iova_offset(iovad, state->addr);
+	size_t size = dma_iova_size(state);
+
+	iommu_dma_free_iova(domain, state->addr - iova_start_pad,
+			iova_align(iovad, size + iova_start_pad), gather);
+}
+
 /**
  * dma_iova_free - Free an IOVA space
  * @dev: Device to free the IOVA space for
@@ -1875,14 +1889,12 @@ EXPORT_SYMBOL_GPL(dma_iova_try_alloc);
  */
 void dma_iova_free(struct device *dev, struct dma_iova_state *state)
 {
-	struct iommu_domain *domain = iommu_get_dma_domain(dev);
-	struct iommu_dma_cookie *cookie = domain->iova_cookie;
-	struct iova_domain *iovad = &cookie->iovad;
-	size_t iova_start_pad = iova_offset(iovad, state->addr);
-	size_t size = dma_iova_size(state);
-
-	iommu_dma_free_iova(domain, state->addr - iova_start_pad,
-			iova_align(iovad, size + iova_start_pad), NULL);
+	/*
+	 * Nothing is linked anymore and every dma_iova_unlink() has already
+	 * invalidated the IOTLB synchronously, so there is no deferred
+	 * invalidation to wait for and the IOVA can be reused right away.
+	 */
+	__dma_iova_free(dev, state, NULL);
 }
 EXPORT_SYMBOL_GPL(dma_iova_free);
 
@@ -2101,42 +2113,59 @@ static void iommu_dma_iova_unlink_range_slow(struct device *dev,
 		arch_sync_dma_flush();
 }
 
-/**
- * dma_iova_unlink - Unlink a range of IOVA space
- * @dev: DMA device
- * @state: IOVA state
- * @offset: offset into the IOVA state to unlink
- * @size: size of the buffer
- * @dir: DMA direction
- * @attrs: attributes of mapping properties
- *
- * Unlink a range of IOVA space for the given IOVA state.
+/*
+ * Unmap a range of IOVA space into @gather. The caller owns @gather and must
+ * retire it, either by iommu_iotlb_sync() or, for a queued gather, by handing
+ * it over to the flush queue together with the IOVA via iommu_dma_free_iova().
  */
-void dma_iova_unlink(struct device *dev, struct dma_iova_state *state,
+static void __dma_iova_unlink(struct device *dev, struct dma_iova_state *state,
 		size_t offset, size_t size, enum dma_data_direction dir,
-		unsigned long attrs)
+		unsigned long attrs, struct iommu_iotlb_gather *gather)
 {
 	struct iommu_domain *domain = iommu_get_dma_domain(dev);
 	struct iommu_dma_cookie *cookie = domain->iova_cookie;
 	struct iova_domain *iovad = &cookie->iovad;
 	dma_addr_t addr = state->addr + offset;
 	size_t iova_start_pad = iova_offset(iovad, addr);
-	struct iommu_iotlb_gather iotlb_gather;
 	size_t unmapped;
 
 	if ((state->__size & DMA_IOVA_USE_SWIOTLB) ||
 	    (!dev_is_dma_coherent(dev) &&
 	     !(attrs & (DMA_ATTR_SKIP_CPU_SYNC | DMA_ATTR_MMIO))))
 		iommu_dma_iova_unlink_range_slow(dev, addr, size, dir, attrs);
 
-	iommu_iotlb_gather_init(&iotlb_gather);
-
 	size = iova_align(iovad, size + iova_start_pad);
 	addr -= iova_start_pad;
-	unmapped = iommu_unmap_fast(domain, addr, size, &iotlb_gather);
+	unmapped = iommu_unmap_fast(domain, addr, size, gather);
 	WARN_ON(unmapped != size);
+}
 
-	iommu_iotlb_sync(domain, &iotlb_gather);
+/**
+ * dma_iova_unlink - Unlink a range of IOVA space
+ * @dev: DMA device
+ * @state: IOVA state
+ * @offset: offset into the IOVA state to unlink
+ * @size: size of the buffer
+ * @dir: DMA direction
+ * @attrs: attributes of mapping properties
+ *

```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`alloc_iova_fast`
- 外部函数：`arch_sync_dma_flush`
- 外部函数：`arch_sync_dma_for_cpu`
- 外部函数：`assert_spin_locked`
- 外部函数：`atomic64_inc`
- 外部函数：`atomic64_read`
- 外部函数：`atomic_read`
- 外部函数：`atomic_xchg`
- 外部函数：`bits_per`
- 外部函数：`dev_is_dma_coherent`
- 外部函数：`dev_notice`
- 外部函数：`dma_get_mask`
- 外部函数：`dma_iova_link`
- 外部函数：`dma_iova_size`
- 外部函数：`flush_iotlb_all`
- 外部函数：`free_iova_fast`
- 外部函数：`iommu_deferred_attach`
- 外部函数：`iommu_dma_init_fq`
- 外部函数：`iommu_get_dma_domain`
- 外部函数：`iommu_get_domain_for_dev`
- 外部函数：`iommu_iotlb_gather_init`
- 外部函数：`iommu_iotlb_sync`
- 外部函数：`iommu_iova_to_phys`
- 外部函数：`iommu_pages_list_splice`
- 外部函数：`iommu_put_pages_list`
- 外部函数：`iommu_unmap_fast`
- 外部函数：`iova_align`
- 外部函数：`iova_offset`
- 外部函数：`iova_pfn`
- 外部函数：`iova_shift`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`min_not_zero`
- 外部函数：`min_t`
- 外部函数：`mod_timer`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`raw_cpu_ptr`
- 外部函数：`smp_mb`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`static_branch_unlikely`
- 外部函数：`swiotlb_tbl_unmap_single`
- 外部函数：`use_dma_iommu`
- 大写宏：`CPU`
- 大写宏：`DAC`
- 大写宏：`DMA`
- 大写宏：`DMA_ATTR_MMIO`
- 大写宏：`DMA_ATTR_REQUIRE_COHERENT`
- 大写宏：`DMA_ATTR_SKIP_CPU_SYNC`
- 大写宏：`DMA_BIT_MASK`
- 大写宏：`DMA_IOVA_USE_SWIOTLB`
- 大写宏：`EXPORT_SYMBOL_GPL`
- 大写宏：`IOMMU`
- 大写宏：`IOMMU_COOKIE_DMA_MSI`
- 大写宏：`IOMMU_DMA_OPTS_PER_CPU_QUEUE`
- 大写宏：`IOMMU_DMA_OPTS_SINGLE_QUEUE`
- 大写宏：`IOMMU_PAGES_LIST_INIT`
- 大写宏：`IOVA`
- 大写宏：`MSI`
- 大写宏：`NULL`
- 大写宏：`PCI`
- 大写宏：`READ_ONCE`
- 大写宏：`SAC`
- 大写宏：`SIZE_MAX`
- 大写宏：`TLB`
- 大写宏：`WARN_ON`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`Avoid`
- 外部类型：`Device`
- 外部类型：`Domain`
- 外部类型：`First`
- 外部类型：`Flush`
- 外部类型：`Free`
- 外部类型：`Full`
- 外部类型：`If`
- 外部类型：`Number`
- 外部类型：`Options`
- 外部类型：`Order`
- 外部类型：`PCIe`
- 外部类型：`Something`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Timer`
- 外部类型：`Try`
- 外部类型：`Unlink`
- 外部类型：`Using`
- 外部类型：`We`
- 外部类型：`atomic64_t`
- 外部类型：`atomic_t`
- 外部类型：`device`
- 外部类型：`dma_addr_t`
- 外部类型：`dma_data_direction`
- 外部类型：`dma_iova_state`
- 外部类型：`iommu_domain`
- 外部类型：`iommu_iotlb_gather`
- 外部类型：`iommu_pages_list`
- 外部类型：`iova_domain`
- 外部类型：`list_head`
- 外部类型：`phys_addr_t`
- 外部类型：`size_t`
- 外部类型：`spinlock_t`
- 外部类型：`timer_list`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-387aed0b09` → 本草稿移入 `cases/defect/auto-linux-387aed0b09/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
