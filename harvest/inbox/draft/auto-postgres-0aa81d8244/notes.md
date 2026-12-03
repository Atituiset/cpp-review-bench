# auto-postgres-0aa81d8244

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
| 外部依赖数（dep_count） | 140 |
| 编译错误数（gcc syntax-only） | 43（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9774003d95385e129e5f2b31c28d7bfe96a76b16 (https://github.com/postgres/postgres/commit/9774003d95385e129e5f2b31c28d7bfe96a76b16)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1753；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9774003d95385e129e5f2b31c28d7bfe96a76b16 Simplify the uniqueness proof for self-join elimination :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -71,23 +71,14 @@ static void remove_rels_from_query_tree(PlannerInfo *root,
 static bool reduce_semijoin_in_jointree(Node *jtnode, Relids syn_righthand);
 static bool rel_supports_distinctness(PlannerInfo *root, RelOptInfo *rel);
 static bool rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel,
-								List *clause_list, List **extra_clauses);
+								List *clause_list);
 static DistinctColInfo *distinct_col_search(int colno, List *distinct_cols);
-static bool innerrel_is_unique_ext(PlannerInfo *root,
-								   Relids joinrelids,
-								   Relids outerrelids,
-								   RelOptInfo *innerrel,
-								   JoinType jointype,
-								   List *restrictlist,
-								   bool force_cache,
-								   List **extra_clauses);
 static bool is_innerrel_unique_for(PlannerInfo *root,
 								   Relids joinrelids,
 								   Relids outerrelids,
 								   RelOptInfo *innerrel,
 								   JoinType jointype,
-								   List *restrictlist,
-								   List **extra_clauses);
+								   List *restrictlist);
 static Node *remove_rel_from_jointree(Node *jtnode, int relid,
 									  Node **orphan_quals, int *nremoved);
 static Node *merge_quals(Node *quals1, Node *quals2);
@@ -354,7 +345,7 @@ join_is_removable(PlannerInfo *root, SpecialJoinInfo *sjinfo)
 	 * Now that we have the relevant equality join clauses, try to prove the
 	 * innerrel distinct.
 	 */
-	if (rel_is_distinct_for(root, innerrel, clause_list, NULL))
+	if (rel_is_distinct_for(root, innerrel, clause_list))
 		return true;
 
 	/*
@@ -652,15 +643,9 @@ rel_supports_distinctness(PlannerInfo *root, RelOptInfo *rel)
  * Note that the passed-in clause_list may be destructively modified!  This
  * is OK for current uses, because the clause_list is built by the caller for
  * the sole purpose of passing to this function.
- *
- * (*extra_clauses) to be set to the right sides of baserestrictinfo clauses,
- * looking like "x = const" if distinctness is derived from such clauses, not
- * joininfo clauses.  Pass NULL to the extra_clauses if this value is not
- * needed.
  */
 static bool
-rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel, List *clause_list,
-					List **extra_clauses)
+rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel, List *clause_list)
 {
 	/*
 	 * We could skip a couple of tests here if we assume all callers checked
@@ -673,10 +658,11 @@ rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel, List *clause_list,
 	{
 		/*
 		 * Examine the indexes to see if we have a matching unique index.
-		 * relation_has_unique_index_for automatically adds any usable
-		 * restriction clauses for the rel, so we needn't do that here.
+		 * relation_has_unique_index_for picks out the usable restriction
+		 * clauses for the rel, so we needn't do that here.
 		 */
-		if (relation_has_unique_index_for(root, rel, clause_list, extra_clauses))
+		if (relation_has_unique_index_for(root, rel, clause_list,
+										  rel->baserestrictinfo))
 			return true;
 	}
 	else if (rel->rtekind == RTE_SUBQUERY)
@@ -1018,35 +1004,9 @@ innerrel_is_unique(PlannerInfo *root,
 				   JoinType jointype,
 				   List *restrictlist,
 				   bool force_cache)
-{
-	return innerrel_is_unique_ext(root, joinrelids, outerrelids, innerrel,
-								  jointype, restrictlist, force_cache, NULL);
-}
-
-/*
- * innerrel_is_unique_ext
- *	  Do the same as innerrel_is_unique(), but also set to (*extra_clauses)
- *	  additional clauses from a baserestrictinfo list used to prove the
- *	  uniqueness.
- *
- * A non-NULL extra_clauses indicates that we're checking for self-join and
- * correspondingly dealing with filtered clauses.
- */
-static bool
-innerrel_is_unique_ext(PlannerInfo *root,
-					   Relids joinrelids,
-					   Relids outerrelids,
-					   RelOptInfo *innerrel,
-					   JoinType jointype,
-					   List *restrictlist,
-					   bool force_cache,
-					   List **extra_clauses)
 {
 	MemoryContext old_context;
 	ListCell   *lc;
-	UniqueRelInfo *uniqueRelInfo;
-	List	   *outer_exprs = NIL;
-	
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bms_add_member`
- 外部函数：`bms_copy`
- 外部函数：`bms_equal`
- 外部函数：`bms_get_singleton_member`
- 外部函数：`bms_is_member`
- 外部函数：`bms_is_subset`
- 外部函数：`bms_membership`
- 外部函数：`bms_next_member`
- 外部函数：`bms_num_members`
- 外部函数：`bms_overlap`
- 外部函数：`bms_singleton_member`
- 外部函数：`bms_union`
- 外部函数：`castNode`
- 外部函数：`clause_sides_match_join`
- 外部函数：`copyObject`
- 外部函数：`elog`
- 外部函数：`find_base_rel`
- 外部函数：`generate_join_implied_equalities`
- 外部函数：`get_leftop`
- 外部函数：`get_relids_in_jointree`
- 外部函数：`get_rightop`
- 外部函数：`innerrel_is_unique_ext`
- 外部函数：`is`
- 外部函数：`join`
- 外部函数：`lappend`
- 外部函数：`lfirst`
- 外部函数：`list_concat`
- 外部函数：`list_length`
- 外部函数：`list_make1`
- 外部函数：`makeFromExpr`
- 外部函数：`makeNode`
- 外部函数：`match_unique_clauses`
- 外部函数：`nodeTag`
- 外部函数：`pull_varnos`
- 外部函数：`query_supports_distinctness`
- 外部函数：`relation_has_unique_index_for`
- 外部函数：`rels`
- 外部函数：`to`
- 外部函数：`unique`
- 大写宏：`AND`
- 大写宏：`BMS_SINGLETON`
- 大写宏：`DISTINCT`
- 大写宏：`ERROR`
- 大写宏：`IS_OUTER_JOIN`
- 大写宏：`JOIN_INNER`
- 大写宏：`JOIN_LEFT`
- 大写宏：`JOIN_SEMI`
- 大写宏：`MERGE`
- 大写宏：`NIL`
- 大写宏：`NULL`
- 大写宏：`PHV`
- 大写宏：`RELOPT_BASEREL`
- 大写宏：`RINFO_IS_PUSHED_DOWN`
- 大写宏：`RTE`
- 大写宏：`RTE_RELATION`
- 大写宏：`RTE_SUBQUERY`
- 大写宏：`SJE`
- 大写宏：`SQL`
- 大写宏：`WHERE`
- 外部类型：`Also`
- 外部类型：`Although`
- 外部类型：`Anything`
- 外部类型：`As`
- 外部类型：`Before`
- 外部类型：`But`
- 外部类型：`Cache`
- 外部类型：`Certainly`
- 外部类型：`Check`
- 外部类型：`Compute`
- 外部类型：`Convert`
- 外部类型：`Determine`
- 外部类型：`DistinctColInfo`
- 外部类型：`Do`
- 外部类型：`Examine`
- 外部类型：`Expr`
- 外部类型：`For`
- 外部类型：`Formerly`
- 外部类型：`FromExpr`
- 外部类型：`Having`
- 外部类型：`Here`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Index`
- 外部类型：`IndexOptInfo`
- 外部类型：`It`
- 外部类型：`JoinExpr`
- 外部类型：`JoinType`
- 外部类型：`Keep`
- 外部类型：`Let`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Look`
- 外部类型：`Make`
- 外部类型：`MemoryContext`
- 外部类型：`Must`
- 外部类型：`Never`
- 外部类型：`No`
- 外部类型：`Node`
- 外部类型：`Note`
- 外部类型：`Nothing`
- 外部类型：`Now`
- 外部类型：`Oid`
- 外部类型：`OpExpr`
- 外部类型：`Otherwise`
- 外部类型：`PHVs`
- 外部类型：`Pass`
- 外部类型：`PlaceHolderInfo`
- 外部类型：`PlaceHolderVars`
- 外部类型：`PlanRowMark`
- 外部类型：`PlannerInfo`
- 外部类型：`Process`
- 外部类型：`Processes`
- 外部类型：`Processing`
- 外部类型：`Query`
- 外部类型：`RangeTblEntry`
- 外部类型：`RangeTblRef`
- 外部类型：`RelOptInfo`
- 外部类型：`Relids`
- 外部类型：`Removing`
- 外部类型：`Replace`
- 外部类型：`Require`
- 外部类型：`RestrictInfo`
- 外部类型：`SRFs`
- 外部类型：`Search`
- 外部类型：`Similarly`
- 外部类型：`Since`
- 外部类型：`Skip`
- 外部类型：`So`
- 外部类型：`Some`
- 外部类型：`Sometimes`
- 外部类型：`SpecialJoinInfo`
- 外部类型：`Success`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Thus`
- 外部类型：`To`
- 外部类型：`Track`
- 外部类型：`UniqueRelInfo`
- 外部类型：`Vars`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-0aa81d8244` → 本草稿移入 `cases/defect/auto-postgres-0aa81d8244/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
