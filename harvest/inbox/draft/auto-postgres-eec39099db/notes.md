# auto-postgres-eec39099db

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#71e406cf4cabbd166d2d9b5273da8e43f37a8f1a](https://github.com/postgres/postgres/commit/71e406cf4cabbd166d2d9b5273da8e43f37a8f1a) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 158 |
| 编译错误数（gcc syntax-only） | 47（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #71e406cf4cabbd166d2d9b5273da8e43f37a8f1a (https://github.com/postgres/postgres/commit/71e406cf4cabbd166d2d9b5273da8e43f37a8f1a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2762；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 71e406cf4cabbd166d2d9b5273da8e43f37a8f1a Wrap variable-free virtual column expansions in FULL JOIN quals :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -81,6 +81,7 @@ typedef struct pullup_replace_vars_context
 	bool	   *outer_hasSubLinks;	/* -> outer query's hasSubLinks */
 	int			varno;			/* varno of subquery */
 	ReplaceWrapOption wrap_option;	/* do we need certain outputs to be PHVs? */
+	bool		process_lateral;	/* do we need to process LATERAL RTEs? */
 	Node	  **rv_cache;		/* cache for results with PHVs */
 } pullup_replace_vars_context;
 
@@ -542,6 +543,7 @@ expand_virtual_generated_columns(PlannerInfo *root, Query *parse,
 		List	   *tlist = NIL;
 		pullup_replace_vars_context rvcontext;
 		List	   *save_exclRelTlist = NIL;
+		FromExpr   *save_jointree;
 
 		for (int i = 0; i < tupdesc->natts; i++)
 		{
@@ -595,6 +597,8 @@ expand_virtual_generated_columns(PlannerInfo *root, Query *parse,
 		rvcontext.varno = rt_index;
 		/* this flag will be set below, if needed */
 		rvcontext.wrap_option = REPLACE_WRAP_NONE;
+		/* LATERAL RTEs are handled by the whole-query pass below */
+		rvcontext.process_lateral = false;
 		/* initialize cache array with indexes 0 .. length(tlist) */
 		rvcontext.rv_cache = palloc0_array(Node *, list_length(tlist) + 1);
 
@@ -624,10 +628,20 @@ expand_virtual_generated_columns(PlannerInfo *root, Query *parse,
 			parse->onConflict->exclRelTlist = NIL;
 		}
 
+		/*
+		 * Detach the jointree and expand its quals separately, since FULL
+		 * JOIN quals must use PHVs for variable-free expressions.
+		 */
+		save_jointree = parse->jointree;
+		parse->jointree = NULL;
+
 		parse = (Query *) pullup_replace_vars((Node *) parse, &rvcontext);
 
 		if (parse->onConflict)
 			parse->onConflict->exclRelTlist = save_exclRelTlist;
+
+		parse->jointree = save_jointree;
+		replace_vars_in_jointree((Node *) parse->jointree, &rvcontext);
 	}
 
 	return parse;
@@ -1644,6 +1658,7 @@ pull_up_simple_subquery(PlannerInfo *root, Node *jtnode, RangeTblEntry *rte,
 	rvcontext.varno = varno;
 	/* this flag will be set below, if needed */
 	rvcontext.wrap_option = REPLACE_WRAP_NONE;
+	rvcontext.process_lateral = true;
 	/* initialize cache array with indexes 0 .. length(tlist) */
 	rvcontext.rv_cache = palloc0_array(Node *, list_length(subquery->targetList) + 1);
 
@@ -2191,6 +2206,7 @@ pull_up_simple_values(PlannerInfo *root, Node *jtnode, RangeTblEntry *rte)
 	rvcontext.outer_hasSubLinks = &parse->hasSubLinks;
 	rvcontext.varno = varno;
 	rvcontext.wrap_option = REPLACE_WRAP_NONE;
+	rvcontext.process_lateral = true;
 	/* initialize cache array with indexes 0 .. length(tlist) */
 	rvcontext.rv_cache = palloc0_array(Node *, list_length(tlist) + 1);
 
@@ -2358,6 +2374,7 @@ pull_up_constant_function(PlannerInfo *root, Node *jtnode,
 	rvcontext.varno = ((RangeTblRef *) jtnode)->rtindex;
 	/* this flag will be set below, if needed */
 	rvcontext.wrap_option = REPLACE_WRAP_NONE;
+	rvcontext.process_lateral = true;
 	/* initialize cache array with indexes 0 .. length(tlist) */
 	rvcontext.rv_cache = palloc0_array(Node *, list_length(rvcontext.targetlist) + 1);
 
@@ -2738,9 +2755,10 @@ perform_pullup_replace_vars(PlannerInfo *root,
 }
 
 /*
- * Helper routine for perform_pullup_replace_vars: do pullup_replace_vars on
- * every expression in the jointree, without changing the jointree structure
- * itself.  Ugly, but there's no other way...
+ * Helper routine for perform_pullup_replace_vars and
+ * expand_virtual_generated_columns: do pullup_replace_vars on every expression
+ * in the jointree, without changing the jointree structure itself.  Ugly, but
+ * there's no other way...
  */
 static void
 replace_vars_in_jointree(Node *jtnode,
@@ -2755,11 +2773,13 @@ replace_vars_in_jointree(Node *jtnode,
 		 * same subquery we're pulling up), it might contain references to the
 		 * target subquery, which we must replace.  We drive this from the
 		 * jointree scan, rather than a scan of the rtable, so that we can
-		 * avoid processing no-longer-referenced RTEs.
+		 * avoid processing no-longer-referenced RTEs.  The caller can tell us
+		 * not to, if it has already processed them.
 		
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`add_nulling_relids`
- 外部函数：`bms_add_member`
- 外部函数：`bms_add_members`
- 外部函数：`bms_del_members`
- 外部函数：`bms_intersect`
- 外部函数：`bms_is_empty`
- 外部函数：`bms_is_member`
- 外部函数：`bms_is_subset`
- 外部函数：`bms_join`
- 外部函数：`bms_make_singleton`
- 外部函数：`bms_next_member`
- 外部函数：`bms_overlap`
- 外部函数：`bms_union`
- 外部函数：`check_stack_depth`
- 外部函数：`contain_nonstrict_functions`
- 外部函数：`contain_vars_of_level`
- 外部函数：`convert_ANY_sublink_to_join`
- 外部函数：`convert_EXISTS_sublink_to_join`
- 外部函数：`convert_VALUES_to_ANY`
- 外部函数：`copyObject`
- 外部函数：`elog`
- 外部函数：`equal`
- 外部函数：`get_notclausearg`
- 外部函数：`info`
- 外部函数：`is_andclause`
- 外部函数：`is_notclause`
- 外部函数：`lappend`
- 外部函数：`length`
- 外部函数：`lfirst`
- 外部函数：`linitial`
- 外部函数：`list_length`
- 外部函数：`makeFromExpr`
- 外部函数：`make_andclause`
- 外部函数：`make_placeholder_expr`
- 外部函数：`memcpy`
- 外部函数：`nodeTag`
- 外部函数：`palloc0_array`
- 外部函数：`palloc_object`
- 外部函数：`possible`
- 外部函数：`pull_varnos`
- 外部函数：`pullup`
- 外部函数：`replace_rte_variables`
- 外部函数：`rt_fetch`
- 外部函数：`subnodes`
- 外部函数：`subquery`
- 外部函数：`table`
- 外部函数：`varnullingrels`
- 大写宏：`AND`
- 大写宏：`ANY`
- 大写宏：`ANY_SUBLINK`
- 大写宏：`ERROR`
- 大写宏：`EXISTS`
- 大写宏：`EXISTS_SUBLINK`
- 大写宏：`JOIN_ANTI`
- 大写宏：`JOIN_FULL`
- 大写宏：`JOIN_INNER`
- 大写宏：`JOIN_LEFT`
- 大写宏：`JOIN_RIGHT`
- 大写宏：`JOIN_RIGHT_ANTI`
- 大写宏：`JOIN_RIGHT_SEMI`
- 大写宏：`JOIN_SEMI`
- 大写宏：`LATERAL`
- 大写宏：`NIL`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`PHV`
- 大写宏：`REPLACEVARS_REPORT_ERROR`
- 大写宏：`REPLACE_WRAP_ALL`
- 大写宏：`REPLACE_WRAP_NONE`
- 大写宏：`REPLACE_WRAP_VARFREE`
- 大写宏：`ROW`
- 大写宏：`RTE`
- 大写宏：`RTE_CTE`
- 大写宏：`RTE_FUNCTION`
- 大写宏：`RTE_GROUP`
- 大写宏：`RTE_JOIN`
- 大写宏：`RTE_NAMEDTUPLESTORE`
- 大写宏：`RTE_RELATION`
- 大写宏：`RTE_RESULT`
- 大写宏：`RTE_SUBQUERY`
- 大写宏：`RTE_TABLEFUNC`
- 大写宏：`RTE_VALUES`
- 大写宏：`TRUE`
- 大写宏：`VALUES`
- 外部类型：`Although`
- 外部类型：`Any`
- 外部类型：`Assert`
- 外部类型：`Because`
- 外部类型：`BoolExpr`
- 外部类型：`Build`
- 外部类型：`But`
- 外部类型：`Cache`
- 外部类型：`Caller`
- 外部类型：`Currently`
- 外部类型：`Else`
- 外部类型：`Expr`
- 外部类型：`Finally`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`FromExpr`
- 外部类型：`Generate`
- 外部类型：`Helper`
- 外部类型：`However`
- 外部类型：`IDs`
- 外部类型：`Identify`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Insert`
- 外部类型：`InvalidAttrNumber`
- 外部类型：`Is`
- 外部类型：`JoinExpr`
- 外部类型：`JoinExprs`
- 外部类型：`Just`
- 外部类型：`Length`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Make`
- 外部类型：`Must`
- 外部类型：`No`
- 外部类型：`Node`
- 外部类型：`Note`
- 外部类型：`Nothing`
- 外部类型：`Notice`
- 外部类型：`Now`
- 外部类型：`Otherwise`
- 外部类型：`PHVs`
- 外部类型：`Per`
- 外部类型：`PlaceHolderVar`
- 外部类型：`PlaceHolderVars`
- 外部类型：`PlannerInfo`
- 外部类型：`Propagate`
- 外部类型：`Query`
- 外部类型：`RTEs`
- 外部类型：`RangeTblEntry`
- 外部类型：`RangeTblRef`
- 外部类型：`Recurse`
- 外部类型：`Recursively`
- 外部类型：`Relids`
- 外部类型：`Return`
- 外部类型：`RowExpr`
- 外部类型：`ScalarArrayOpExpr`
- 外部类型：`Set`
- 外部类型：`Simple`
- 外部类型：`Since`
- 外部类型：`So`
- 外部类型：`Stop`
- 外部类型：`SubLink`
- 外部类型：`System`
- 外部类型：`TableFunc`
- 外部类型：`TableSampleClause`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Ugly`
- 外部类型：`Use`
- 外部类型：`Var`
- 外部类型：`Vars`
- 外部类型：`We`
- 外部类型：`Yes`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-eec39099db` → 本草稿移入 `cases/defect/auto-postgres-eec39099db/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
