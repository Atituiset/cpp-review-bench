# auto-postgres-acf484af31

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#dee477fc3c25975d5d72206abcfbf2152ff8dc29](https://github.com/postgres/postgres/commit/dee477fc3c25975d5d72206abcfbf2152ff8dc29) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #dee477fc3c25975d5d72206abcfbf2152ff8dc29 (https://github.com/postgres/postgres/commit/dee477fc3c25975d5d72206abcfbf2152ff8dc29)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2695；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT dee477fc3c25975d5d72206abcfbf2152ff8dc29 Fix whole-row references to JOIN USING aliases over CTE cycle columns :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2684,16 +2684,25 @@ transformWholeRowRef(ParseState *pstate, ParseNamespaceItem *nsitem,
 	else
 	{
 		RowExpr    *rowexpr;
+		List	   *fields;
+		ListCell   *lc;
 
 		/*
-		 * We want only the columns listed in p_names->colnames, and we should
-		 * use those names not whatever possibly-aliased names are in the RTE.
-		 * We needn't worry about marking the RTE for SELECT access, as the
-		 * common columns are surely so marked already.
+		 * We want only as many columns as are listed in p_names->colnames,
+		 * and we should use those names not whatever possibly-aliased names
+		 * are in the RTE.  We needn't worry about marking the RTE for SELECT
+		 * access, as the common columns are surely so marked already.  But we
+		 * do need to mark the columns as nullable by outer joins as needed.
 		 */
+		expandRTE(nsitem->p_rte, nsitem->p_rtindex, sublevels_up,
+				  nsitem->p_returning_type, location, false, NULL, &fields);
+		fields = list_truncate(fields,
+							   list_length(nsitem->p_names->colnames));
+		foreach(lc, fields)
+			markNullableIfNeeded(pstate, lfirst_node(Var, lc));
+
 		rowexpr = makeNode(RowExpr);
-		rowexpr->args = expandNSItemVars(pstate, nsitem, sublevels_up,
-										 location, NULL);
+		rowexpr->args = fields;
 		rowexpr->row_typeid = RECORDOID;
 		rowexpr->row_format = COERCE_IMPLICIT_CAST;
 		rowexpr->colnames = copyObject(nsitem->p_names->colnames);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`copyObject`
- 外部函数：`expandNSItemVars`
- 外部函数：`makeNode`
- 大写宏：`COERCE_IMPLICIT_CAST`
- 大写宏：`NULL`
- 大写宏：`RECORDOID`
- 大写宏：`RTE`
- 大写宏：`SELECT`
- 外部类型：`RowExpr`
- 外部类型：`We`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-postgres-acf484af31` → 本草稿移入 `cases/defect/auto-postgres-acf484af31/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
