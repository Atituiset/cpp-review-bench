# auto-postgres-98b26166c8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9774003d95385e129e5f2b31c28d7bfe96a76b16](https://github.com/postgres/postgres/commit/9774003d95385e129e5f2b31c28d7bfe96a76b16) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 41 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9774003d95385e129e5f2b31c28d7bfe96a76b16 (https://github.com/postgres/postgres/commit/9774003d95385e129e5f2b31c28d7bfe96a76b16)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 4251；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9774003d95385e129e5f2b31c28d7bfe96a76b16 Simplify the uniqueness proof for self-join elimination :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4133,16 +4133,15 @@ ec_member_matches_indexcol(PlannerInfo *root, RelOptInfo *rel,
  * outer_is_left flag is used to identify which side we should look at:
  * left side if outer_is_left is false, right side if it is true.
  *
- * The caller need only supply equality conditions arising from joins;
- * this routine automatically adds in any usable baserestrictinfo clauses.
+ * The caller need only supply equality conditions arising from joins in
+ * restrictlist, plus a list of the relation's restriction clauses in
+ * base_restrictions, from which this routine picks out the usable ones.
+ * That is normally rel->baserestrictinfo, but can be a subset of it.
  * (Note that the passed-in restrictlist will be destructively modified!)
- *
- * If extra_clauses isn't NULL, return baserestrictinfo clauses which were used
- * to derive uniqueness.
  */
 bool
 relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
-							  List *restrictlist, List **extra_clauses)
+							  List *restrictlist, List *base_restrictions)
 {
 	ListCell   *ic;
 
@@ -4151,10 +4150,10 @@ relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
 		return false;
 
 	/*
-	 * Examine the rel's restriction clauses for usable var = const clauses
+	 * Examine the given restriction clauses for usable var = const clauses
 	 * that we can add to the restrictlist.
 	 */
-	foreach(ic, rel->baserestrictinfo)
+	foreach(ic, base_restrictions)
 	{
 		RestrictInfo *restrictinfo = (RestrictInfo *) lfirst(ic);
 
@@ -4196,7 +4195,6 @@ relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
 	{
 		IndexOptInfo *ind = (IndexOptInfo *) lfirst(ic);
 		int			c;
-		List	   *exprs = NIL;
 
 		/*
 		 * If the index is not unique, or not immediately enforced, or if it's
@@ -4247,26 +4245,7 @@ relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
 					rexpr = get_leftop(rinfo->clause);
 
 				if (match_index_to_operand(rexpr, c, ind))
-				{
-					if (bms_membership(rinfo->clause_relids) == BMS_SINGLETON)
-					{
-						MemoryContext oldMemCtx =
-							MemoryContextSwitchTo(root->planner_cxt);
-
-						/*
-						 * Add filter clause into a list allowing caller to
-						 * know if uniqueness have made not only by join
-						 * clauses.
-						 */
-						Assert(bms_is_empty(rinfo->left_relids) ||
-							   bms_is_empty(rinfo->right_relids));
-						if (extra_clauses)
-							exprs = lappend(exprs, rinfo);
-						MemoryContextSwitchTo(oldMemCtx);
-					}
-
 					break;		/* found a match; column is unique */
-				}
 			}
 
 			if (lc == NULL)
@@ -4275,11 +4254,7 @@ relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
 
 		/* Matched all key columns of this index? */
 		if (c == ind->nkeycolumns)
-		{
-			if (extra_clauses)
-				*extra_clauses = exprs;
 			return true;
-		}
 	}
 
 	return false;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bms_is_empty`
- 外部函数：`bms_membership`
- 外部函数：`elog`
- 外部函数：`equal`
- 外部函数：`eval_const_expressions`
- 外部函数：`get_leftop`
- 外部函数：`lappend`
- 外部函数：`lfirst`
- 外部函数：`list_head`
- 外部函数：`lnext`
- 外部函数：`operand`
- 外部函数：`strip_noop_phvs`
- 大写宏：`BMS_SINGLETON`
- 大写宏：`ERROR`
- 大写宏：`NIL`
- 大写宏：`NULL`
- 外部类型：`Add`
- 外部类型：`Again`
- 外部类型：`Does`
- 外部类型：`Examine`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Index`
- 外部类型：`IndexOptInfo`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Matched`
- 外部类型：`MemoryContext`
- 外部类型：`Node`
- 外部类型：`Note`
- 外部类型：`PlaceHolderVar`
- 外部类型：`PlaceHolderVars`
- 外部类型：`PlannerInfo`
- 外部类型：`RelOptInfo`
- 外部类型：`RelabelType`
- 外部类型：`RelabelTypes`
- 外部类型：`RestrictInfo`
- 外部类型：`Simple`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Var`
- 外部类型：`While`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-98b26166c8` → 本草稿移入 `cases/defect/auto-postgres-98b26166c8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
