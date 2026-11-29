# auto-postgres-ae1d834ec9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9b0d1a3539796582fd97b0855bb9afce5b0ad97d](https://github.com/postgres/postgres/commit/9b0d1a3539796582fd97b0855bb9afce5b0ad97d) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 43 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9b0d1a3539796582fd97b0855bb9afce5b0ad97d (https://github.com/postgres/postgres/commit/9b0d1a3539796582fd97b0855bb9afce5b0ad97d)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 298；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9b0d1a3539796582fd97b0855bb9afce5b0ad97d Fix GiST contained-by scans of multiranges :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -265,6 +265,43 @@ multirange_gist_compress(PG_FUNCTION_ARGS)
 	PG_RETURN_POINTER(entry);
 }
 
+/*
+ * Check if given multirange might contain another multirange by the union
+ * range of latter.  We can't consider multirange gaps as union range don't
+ * contain them.  But the union range must contain another union range.
+ */
+static bool
+multirange_contains_union_range(TypeCacheEntry *rangetyp,
+								const MultirangeType *mr,
+								const RangeType *r)
+{
+	RangeBound	lower1,
+				upper1,
+				lower2,
+				upper2,
+				tmp;
+	bool		empty;
+
+	/*
+	 * The empty multirange is contained by every multirange (even by an empty
+	 * one).
+	 */
+	if (RangeIsEmpty(r))
+		return true;
+
+	if (MultirangeIsEmpty(mr))
+		return false;
+
+	/* Multirange might contain multirange if union range contains union range */
+	range_deserialize(rangetyp, r, &lower2, &upper2, &empty);
+	Assert(!empty);
+	multirange_get_bounds(rangetyp, mr, 0, &lower1, &tmp);
+	multirange_get_bounds(rangetyp, mr, mr->rangeCount - 1, &tmp, &upper1);
+
+	return (range_cmp_bounds(rangetyp, &lower1, &lower2) <= 0 &&
+			range_cmp_bounds(rangetyp, &upper1, &upper2) >= 0);
+}
+
 /* GiST query consistency check for multiranges */
 Datum
 multirange_gist_consistent(PG_FUNCTION_ARGS)
@@ -295,8 +332,22 @@ multirange_gist_consistent(PG_FUNCTION_ARGS)
 	if (GIST_LEAF(entry))
 	{
 		if (!OidIsValid(subtype) || subtype == ANYMULTIRANGEOID)
-			result = range_gist_consistent_leaf_multirange(typcache, strategy, key,
-														   DatumGetMultirangeTypeP(query));
+		{
+			/*
+			 * The union range is not necessarily contained by a multirange
+			 * that contains the original multirange, because it also covers
+			 * the gaps in the original multirange.  Use a special test
+			 * function for this case.
+			 */
+			if (strategy != RANGESTRAT_CONTAINED_BY)
+				result = range_gist_consistent_leaf_multirange(typcache, strategy,
+															   key,
+															   DatumGetMultirangeTypeP(query));
+			else
+				result = multirange_contains_union_range(typcache,
+														 DatumGetMultirangeTypeP(query),
+														 key);
+		}
 		else if (subtype == ANYRANGEOID)
 			result = range_gist_consistent_leaf_range(typcache, strategy, key,
 													  DatumGetRangeTypeP(query));
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`elog`
- 外部函数：`multirange_contains_range_internal`
- 外部函数：`multirange_get_bounds`
- 外部函数：`range_adjacent_internal`
- 外部函数：`range_adjacent_multirange_internal`
- 外部函数：`range_after_internal`
- 外部函数：`range_after_multirange_internal`
- 外部函数：`range_before_internal`
- 外部函数：`range_before_multirange_internal`
- 外部函数：`range_cmp_bounds`
- 外部函数：`range_contained_by_internal`
- 外部函数：`range_contains_internal`
- 外部函数：`range_contains_multirange_internal`
- 外部函数：`range_deserialize`
- 外部函数：`range_eq_internal`
- 外部函数：`range_overlaps_internal`
- 外部函数：`range_overlaps_multirange_internal`
- 外部函数：`range_overleft_internal`
- 外部函数：`range_overleft_multirange_internal`
- 外部函数：`range_overright_internal`
- 外部函数：`range_overright_multirange_internal`
- 大写宏：`ANYMULTIRANGEOID`
- 大写宏：`ANYRANGEOID`
- 大写宏：`ERROR`
- 大写宏：`GIST_LEAF`
- 大写宏：`PG_FUNCTION_ARGS`
- 大写宏：`PG_RETURN_POINTER`
- 大写宏：`RANGESTRAT_ADJACENT`
- 大写宏：`RANGESTRAT_AFTER`
- 大写宏：`RANGESTRAT_BEFORE`
- 大写宏：`RANGESTRAT_CONTAINED_BY`
- 大写宏：`RANGESTRAT_CONTAINS`
- 大写宏：`RANGESTRAT_EQ`
- 大写宏：`RANGESTRAT_OVERLAPS`
- 大写宏：`RANGESTRAT_OVERLEFT`
- 大写宏：`RANGESTRAT_OVERRIGHT`
- 外部类型：`Datum`
- 外部类型：`GiST`
- 外部类型：`MultirangeType`
- 外部类型：`RangeBound`
- 外部类型：`RangeType`
- 外部类型：`StrategyNumber`
- 外部类型：`TypeCacheEntry`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-ae1d834ec9` → 本草稿移入 `cases/defect/auto-postgres-ae1d834ec9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
