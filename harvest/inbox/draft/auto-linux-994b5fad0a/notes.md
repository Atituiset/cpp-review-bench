# auto-linux-994b5fad0a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#d544377548e72e2c9e3e1f30121799f77030d16b](https://github.com/torvalds/linux/commit/d544377548e72e2c9e3e1f30121799f77030d16b) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 121 |
| 编译错误数（gcc syntax-only） | 35（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d544377548e72e2c9e3e1f30121799f77030d16b (https://github.com/torvalds/linux/commit/d544377548e72e2c9e3e1f30121799f77030d16b)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1027；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d544377548e72e2c9e3e1f30121799f77030d16b Merge tag 'mm-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/mm/linux :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -978,89 +978,33 @@ int __meminit radix__vmemmap_create_mapping(unsigned long start,
 	return 0;
 }
 
-#ifdef CONFIG_ARCH_WANT_OPTIMIZE_DAX_VMEMMAP
-bool vmemmap_can_optimize(struct vmem_altmap *altmap, struct dev_pagemap *pgmap)
-{
-	if (radix_enabled())
-		return __vmemmap_can_optimize(altmap, pgmap);
-
-	return false;
-}
-#endif
-
-int __meminit vmemmap_check_pmd(pmd_t *pmdp, int node,
-				unsigned long addr, unsigned long next)
-{
-	int large = pmd_leaf(*pmdp);
-
-	if (large)
-		vmemmap_verify(pmdp_ptep(pmdp), node, addr, next);
-
-	return large;
-}
-
-void __meminit vmemmap_set_pmd(pmd_t *pmdp, void *p, int node,
-			       unsigned long addr, unsigned long next)
-{
-	pte_t entry;
-	pte_t *ptep = pmdp_ptep(pmdp);
-
-	VM_BUG_ON(!IS_ALIGNED(addr, PMD_SIZE));
-	entry = pfn_pte(__pa(p) >> PAGE_SHIFT, PAGE_KERNEL);
-	set_pte_at(&init_mm, addr, ptep, entry);
-	asm volatile("ptesync": : :"memory");
-
-	vmemmap_verify(ptep, node, addr, next);
-}
-
 static pte_t * __meminit radix__vmemmap_pte_populate(pmd_t *pmdp, unsigned long addr,
 						     int node,
-						     struct vmem_altmap *altmap,
-						     struct page *reuse)
+						     struct vmem_altmap *altmap)
 {
 	pte_t *pte = pte_offset_kernel(pmdp, addr);
 
 	if (pte_none(*pte)) {
 		pte_t entry;
 		void *p;
 
-		if (!reuse) {
-			/*
-			 * make sure we don't create altmap mappings
-			 * covering things outside the device.
-			 */
-			if (altmap && altmap_cross_boundary(altmap, addr, PAGE_SIZE))
-				altmap = NULL;
-
-			p = vmemmap_alloc_block_buf(PAGE_SIZE, node, altmap);
-			if (!p && altmap)
-				p = vmemmap_alloc_block_buf(PAGE_SIZE, node, NULL);
-			if (!p)
-				return NULL;
-			pr_debug("PAGE_SIZE vmemmap mapping\n");
-		} else {
-			/*
-			 * When a PTE/PMD entry is freed from the init_mm
-			 * there's a free_pages() call to this page allocated
-			 * above. Thus this try_get_page() is paired with the
-			 * put_page_testzero() on the freeing path.
-			 * This can only called by certain ZONE_DEVICE path,
-			 * and through vmemmap_populate_compound_pages() when
-			 * slab is available.
-			 *
-			 * Use try_get_page() to prevent the shared page refcount
-			 * from overflowing.
-			 */
-			if (!try_get_page(reuse))
-				return NULL;
-			p = page_to_virt(reuse);
-			pr_debug("Tail page reuse vmemmap mapping\n");
-		}
+		/*
+		 * make sure we don't create altmap mappings
+		 * covering things outside the device.
+		 */
+		if (altmap && altmap_cross_boundary(altmap, addr, PAGE_SIZE))
+			altmap = NULL;
+
+		p = vmemmap_alloc_block_buf(PAGE_SIZE, node, altmap);
+		if (!p && altmap)
+			p = vmemmap_alloc_block_buf(PAGE_SIZE, node, NULL);
+		if (!p)
+			return NULL;
+		pr_debug("PAGE_SIZE vmemmap mapping\n");
 
 		VM_BUG_ON(!PAGE_ALIGNED(addr));
 		entry = pfn_pte(__pa(p) >> PAGE_SHIFT, PAGE_KERNEL);
 		set_pte_at(&init_mm, addr, pte, entry);
-		asm volatile("ptesync": : :"memory");
 	}
 	return pte;
 }
@@ -1114,8 +1058,6 @@ static inline pte_t *vmemmap_pte_alloc(pmd_t *pmdp, int node,
 	return pte_offset_kernel(pmdp, address);
 }
 
-
-
 int __meminit radix__vmemmap_populate(unsigned long start, unsigned long end, int node,
 				      struct vmem_altmap *altmap)
 {
@@ -1129,7 +1071,7 @@ int __meminit radix__vmemmap_populate(unsigned long start, unsigned long end, in
 	unsigned long pfn = page_to_pfn((struct page *)start);
 
 	if (vmemmap_optimizable_order(pfn_to_section_compound_order(pfn)))
-		return vmemmap_populate_compound_pages(pfn, start, end, node, NULL);
+		return vmemmap_populate_hugepages(start, end, node, NULL);
 	/*
 	 * If altmap is present, Make sure we align the start vmemmap addr
 	 * to PAGE_SIZE so that we calculate the correct start_pfn in
@@ -1215,7 +1157,7 @@ int __meminit radix__vmemmap_populate(unsigned long start, unsigned long end, in
 		if (!pte)
 			return -ENOMEM;
 
-		pte = radix__vmemmap_pte_populate(pmd, addr, node, altmap, NULL);
+		pte = radix__vmemmap_pte_populate(pmd, addr, node, altmap);
 		if (!pte)
 			return -ENOMEM;
 
@@ -122
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__free_pages`
- 外部函数：`__pa`
- 外部函数：`__vmemmap_can_optimize`
- 外部函数：`altmap_cross_boundary`
- 外部函数：`device_zone`
- 外部函数：`free_pages`
- 外部函数：`free_reserved_page`
- 外部函数：`get_order`
- 外部函数：`memblock_alloc_try_nid`
- 外部函数：`p4d_clear`
- 外部函数：`p4d_leaf`
- 外部函数：`p4d_none`
- 外部函数：`p4d_offset`
- 外部函数：`p4d_pgtable`
- 外部函数：`p4d_populate`
- 外部函数：`p4d_present`
- 外部函数：`page_to_pfn`
- 外部函数：`page_to_virt`
- 外部函数：`panic`
- 外部函数：`pfn_pte`
- 外部函数：`pfn_to_section_compound_order`
- 外部函数：`pgd_addr_end`
- 外部函数：`pgd_offset_k`
- 外部函数：`pmd_addr_end`
- 外部函数：`pmd_alloc`
- 外部函数：`pmd_clear`
- 外部函数：`pmd_free`
- 外部函数：`pmd_index`
- 外部函数：`pmd_leaf`
- 外部函数：`pmd_none`
- 外部函数：`pmd_offset`
- 外部函数：`pmd_page`
- 外部函数：`pmd_page_vaddr`
- 外部函数：`pmd_populate`
- 外部函数：`pmd_present`
- 外部函数：`pmdp_ptep`
- 外部函数：`pr_debug`
- 外部函数：`pte_alloc_kernel`
- 外部函数：`pte_clear`
- 外部函数：`pte_free_kernel`
- 外部函数：`pte_index`
- 外部函数：`pte_none`
- 外部函数：`pte_offset_kernel`
- 外部函数：`pte_page`
- 外部函数：`pte_present`
- 外部函数：`pud_addr_end`
- 外部函数：`pud_alloc`
- 外部函数：`pud_clear`
- 外部函数：`pud_free`
- 外部函数：`pud_index`
- 外部函数：`pud_leaf`
- 外部函数：`pud_none`
- 外部函数：`pud_offset`
- 外部函数：`pud_pgtable`
- 外部函数：`pud_populate`
- 外部函数：`pud_present`
- 外部函数：`put_page_testzero`
- 外部函数：`radix__flush_tlb_kernel_range`
- 外部函数：`radix_enabled`
- 外部函数：`set_pte_at`
- 外部函数：`slab_is_available`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`try_get_page`
- 外部函数：`unlikely`
- 外部函数：`update_page_count`
- 外部函数：`vmem_altmap_free`
- 外部函数：`vmemmap_alloc_block_buf`
- 外部函数：`vmemmap_optimizable_order`
- 外部函数：`vmemmap_page_is_unused`
- 外部函数：`vmemmap_populated`
- 外部函数：`vmemmap_shared_tail_page`
- 外部函数：`vmemmap_verify`
- 外部函数：`volatile`
- 大写宏：`ALIGN_DOWN`
- 大写宏：`CONFIG_ARCH_WANT_OPTIMIZE_DAX_VMEMMAP`
- 大写宏：`CONFIG_MEMORY_HOTPLUG`
- 大写宏：`CONFIG_SPARSEMEM_VMEMMAP`
- 大写宏：`ENOMEM`
- 大写宏：`IS_ALIGNED`
- 大写宏：`MEMBLOCK_ALLOC_ANYWHERE`
- 大写宏：`MEMBLOCK_LOW_LIMIT`
- 大写宏：`MMU_PAGE_1G`
- 大写宏：`MMU_PAGE_2M`
- 大写宏：`NULL`
- 大写宏：`P4D_SIZE`
- 大写宏：`PAGE_ALIGNED`
- 大写宏：`PAGE_KERNEL`
- 大写宏：`PAGE_MASK`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PMD`
- 大写宏：`PMD_SIZE`
- 大写宏：`PTE`
- 大写宏：`PTRS_PER_PMD`
- 大写宏：`PTRS_PER_PTE`
- 大写宏：`PTRS_PER_PUD`
- 大写宏：`PUD_SIZE`
- 大写宏：`READ_ONCE`
- 大写宏：`VM_BUG_ON`
- 大写宏：`WARN_ONCE`
- 大写宏：`ZONE_DEVICE`
- 外部类型：`All`
- 外部类型：`Failed`
- 外部类型：`If`
- 外部类型：`Make`
- 外部类型：`Populate`
- 外部类型：`Skip`
- 外部类型：`Tail`
- 外部类型：`This`
- 外部类型：`Thus`
- 外部类型：`Use`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`dev_pagemap`
- 外部类型：`p4d_t`
- 外部类型：`page`
- 外部类型：`pgd_t`
- 外部类型：`phys_addr_t`
- 外部类型：`pmd_t`
- 外部类型：`pte_t`
- 外部类型：`pud_t`
- 外部类型：`vmem_altmap`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-994b5fad0a` → 本草稿移入 `cases/defect/auto-linux-994b5fad0a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
