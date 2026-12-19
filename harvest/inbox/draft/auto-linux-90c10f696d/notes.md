# auto-linux-90c10f696d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d](https://github.com/torvalds/linux/commit/bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 30（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d (https://github.com/torvalds/linux/commit/bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 398；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d Merge tag 'mm-core-7.4-rc8' of git://git.kernel.org/pub/scm/linux/kernel/git/mm/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -395,7 +395,11 @@ static void __init huge_zero_shrinker_exit(void)
 
 struct folio *mm_get_huge_zero_folio(struct mm_struct *mm)
 {
-	if (mm_flags_test(MMF_HUGE_ZERO_FOLIO, mm))
+	/*
+	 * Paired with the full barrier of mm_flags_test_and_set().
+	 * The flag implies huge_zero_folio is visible.
+	 */
+	if (mm_flags_test_acquire(MMF_HUGE_ZERO_FOLIO, mm))
 		return READ_ONCE(huge_zero_folio);
 
 	if (!get_huge_zero_folio())
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atomic_inc`
- 外部函数：`atomic_inc_not_zero`
- 外部函数：`atomic_set_release`
- 外部函数：`count_vm_event`
- 外部函数：`folio_alloc`
- 外部函数：`folio_clear_large_rmappable`
- 外部函数：`folio_pfn`
- 外部函数：`folio_put`
- 外部函数：`likely`
- 外部函数：`mm_flags_test`
- 外部函数：`shrink_huge_zero_folio_scan`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`unlikely`
- 大写宏：`GFP_TRANSHUGE`
- 大写宏：`HPAGE_PMD_ORDER`
- 大写宏：`MMF_HUGE_ZERO_FOLIO`
- 大写宏：`NULL`
- 大写宏：`READ_ONCE`
- 大写宏：`THP_ZERO_PAGE_ALLOC`
- 大写宏：`THP_ZERO_PAGE_ALLOC_FAILED`
- 大写宏：`WRITE_ONCE`
- 外部类型：`Explicitly`
- 外部类型：`Paired`
- 外部类型：`Somebody`
- 外部类型：`folio`
- 外部类型：`mm_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-90c10f696d` → 本草稿移入 `cases/defect/auto-linux-90c10f696d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
