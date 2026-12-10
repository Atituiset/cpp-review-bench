# auto-linux-0245830663

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#15e8f9651c2027eaee7a0db01a8a219876f47287](https://github.com/torvalds/linux/commit/15e8f9651c2027eaee7a0db01a8a219876f47287) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 87 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #15e8f9651c2027eaee7a0db01a8a219876f47287 (https://github.com/torvalds/linux/commit/15e8f9651c2027eaee7a0db01a8a219876f47287)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 89；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 15e8f9651c2027eaee7a0db01a8a219876f47287 Merge tag 's390-7.4-4' of git://git.kernel.org/pub/scm/linux/kernel/git/s390/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -76,6 +76,13 @@ static void pgt_set(unsigned long *old, unsigned long new, unsigned long addr,
 	}
 }
 
+static bool is_identity_range(unsigned long addr, unsigned long end)
+{
+	unsigned long identity_end = __identity_base + ident_map_size;
+
+	return addr >= __identity_base && end <= identity_end;
+}
+
 static int walk_pte_level(pmd_t *pmdp, unsigned long addr, unsigned long end,
 			  unsigned long flags)
 {
@@ -86,8 +93,11 @@ static int walk_pte_level(pmd_t *pmdp, unsigned long addr, unsigned long end,
 	ptep = pte_offset_kernel(pmdp, addr);
 	do {
 		new = ptep_get(ptep);
-		if (pte_none(new))
-			return -EINVAL;
+		if (pte_none(new)) {
+			if (!is_identity_range(addr, addr + PAGE_SIZE))
+				return -EINVAL;
+			goto skip;
+		}
 		if (flags & SET_MEMORY_RO)
 			new = pte_wrprotect(new);
 		else if (flags & SET_MEMORY_RW)
@@ -103,6 +113,7 @@ static int walk_pte_level(pmd_t *pmdp, unsigned long addr, unsigned long end,
 			new = set_pte_bit(new, PAGE_KERNEL);
 		}
 		pgt_set((unsigned long *)ptep, pte_val(new), addr, CRDTE_DTT_PAGE);
+skip:
 		ptep++;
 		addr += PAGE_SIZE;
 	} while (addr < end);
@@ -172,9 +183,12 @@ static int walk_pmd_level(pud_t *pudp, unsigned long addr, unsigned long end,
 	pmdp = pmd_offset(pudp, addr);
 	do {
 		pmd = pmdp_get(pmdp);
-		if (pmd_none(pmd))
-			return -EINVAL;
 		next = pmd_addr_end(addr, end);
+		if (pmd_none(pmd)) {
+			if (!is_identity_range(addr, next))
+				return -EINVAL;
+			goto skip;
+		}
 		if (pmd_leaf(pmd)) {
 			need_split  = !!(flags & SET_MEMORY_4K);
 			need_split |= !!(addr & ~PMD_MASK);
@@ -191,6 +205,7 @@ static int walk_pmd_level(pud_t *pudp, unsigned long addr, unsigned long end,
 			if (rc)
 				return rc;
 		}
+skip:
 		pmdp++;
 		addr = next;
 	} while (addr < end);
@@ -260,9 +275,12 @@ static int walk_pud_level(p4d_t *p4d, unsigned long addr, unsigned long end,
 	pudp = pud_offset(p4d, addr);
 	do {
 		pud = pudp_get(pudp);
-		if (pud_none(pud))
-			return -EINVAL;
 		next = pud_addr_end(addr, end);
+		if (pud_none(pud)) {
+			if (!is_identity_range(addr, next))
+				return -EINVAL;
+			goto skip;
+		}
 		if (pud_leaf(pud)) {
 			need_split  = !!(flags & SET_MEMORY_4K);
 			need_split |= !!(addr & ~PUD_MASK);
@@ -277,6 +295,7 @@ static int walk_pud_level(p4d_t *p4d, unsigned long addr, unsigned long end,
 		} else {
 			rc = walk_pmd_level(pudp, addr, next, flags);
 		}
+skip:
 		pudp++;
 		addr = next;
 	} while (addr < end && !rc);
@@ -292,10 +311,14 @@ static int walk_p4d_level(pgd_t *pgd, unsigned long addr, unsigned long end,
 
 	p4dp = p4d_offset(pgd, addr);
 	do {
-		if (p4d_none(p4dp_get(p4dp)))
-			return -EINVAL;
 		next = p4d_addr_end(addr, end);
+		if (p4d_none(p4dp_get(p4dp))) {
+			if (!is_identity_range(addr, next))
+				return -EINVAL;
+			goto skip;
+		}
 		rc = walk_pud_level(p4dp, addr, next, flags);
+skip:
 		p4dp++;
 		addr = next;
 	} while (addr < end && !rc);
@@ -308,18 +331,24 @@ static int change_page_attr(unsigned long addr, unsigned long end,
 			    unsigned long flags)
 {
 	unsigned long next;
-	int rc = -EINVAL;
 	pgd_t *pgdp;
+	int rc = 0;
 
 	pgdp = pgd_offset_k(addr);
 	do {
-		if (pgd_none(pgdp_get(pgdp)))
-			break;
 		next = pgd_addr_end(addr, end);
+		if (pgd_none(pgdp_get(pgdp))) {
+			if (!is_identity_range(addr, next))
+				return -EINVAL;
+			goto skip;
+		}
 		rc = walk_p4d_level(pgdp, addr, next, flags);
 		if (rc)
 			break;
-	} while (pgdp++, addr = next, addr < end && !rc);
+skip:
+		pgdp++;
+		addr = next;
+	} while (addr < end && !rc);
 	return rc;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__pa`
- 外部函数：`__pgprot`
- 外部函数：`__pmd`
- 外部函数：`__pte`
- 外部函数：`__pud`
- 外部函数：`clear_pmd_bit`
- 外部函数：`clear_pud_bit`
- 外部函数：`cpu_has_edat2`
- 外部函数：`crdte`
- 外部函数：`cspg`
- 外部函数：`get_lowcore`
- 外部函数：`pgprot_val`
- 外部函数：`pmd_addr_end`
- 外部函数：`pmd_leaf`
- 外部函数：`pmd_mkdirty`
- 外部函数：`pmd_mkwrite_novma`
- 外部函数：`pmd_none`
- 外部函数：`pmd_offset`
- 外部函数：`pmd_pfn`
- 外部函数：`pmd_val`
- 外部函数：`pmd_wrprotect`
- 外部函数：`pmdp_get`
- 外部函数：`pte_none`
- 外部函数：`pte_offset_kernel`
- 外部函数：`pte_val`
- 外部函数：`pte_wrprotect`
- 外部函数：`ptep_get`
- 外部函数：`pud_addr_end`
- 外部函数：`pud_leaf`
- 外部函数：`pud_mkdirty`
- 外部函数：`pud_mkwrite`
- 外部函数：`pud_none`
- 外部函数：`pud_offset`
- 外部函数：`pud_pfn`
- 外部函数：`pud_val`
- 外部函数：`pud_wrprotect`
- 外部函数：`pudp_get`
- 外部函数：`set_pmd`
- 外部函数：`set_pmd_bit`
- 外部函数：`set_pte`
- 外部函数：`set_pte_bit`
- 外部函数：`set_pud_bit`
- 外部函数：`update_page_count`
- 外部函数：`vmem_crst_alloc`
- 外部函数：`vmem_pte_alloc`
- 大写宏：`CRDTE_DTT_PAGE`
- 大写宏：`CRDTE_DTT_REGION3`
- 大写宏：`CRDTE_DTT_SEGMENT`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`PAGE_KERNEL`
- 大写宏：`PAGE_KERNEL_RO`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PG_DIRECT_MAP_1M`
- 大写宏：`PG_DIRECT_MAP_2G`
- 大写宏：`PG_DIRECT_MAP_4K`
- 大写宏：`PMD_MASK`
- 大写宏：`PMD_SIZE`
- 大写宏：`PTRS_PER_PMD`
- 大写宏：`PTRS_PER_PTE`
- 大写宏：`PTRS_PER_PUD`
- 大写宏：`PUD_MASK`
- 大写宏：`PUD_SIZE`
- 大写宏：`REGION3_KERNEL`
- 大写宏：`SEGMENT_KERNEL`
- 大写宏：`SEGMENT_KERNEL_RO`
- 大写宏：`SET_MEMORY_4K`
- 大写宏：`SET_MEMORY_DEF`
- 大写宏：`SET_MEMORY_INV`
- 大写宏：`SET_MEMORY_NX`
- 大写宏：`SET_MEMORY_RO`
- 大写宏：`SET_MEMORY_RW`
- 大写宏：`SET_MEMORY_X`
- 外部类型：`p4d_t`
- 外部类型：`pgd_t`
- 外部类型：`pmd_t`
- 外部类型：`pte_t`
- 外部类型：`pud_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-0245830663` → 本草稿移入 `cases/defect/auto-linux-0245830663/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
