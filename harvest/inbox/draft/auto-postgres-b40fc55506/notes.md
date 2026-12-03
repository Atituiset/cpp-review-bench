# auto-postgres-b40fc55506

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f68727292ae2e5dcce7d439a897b5dd96c4414c0](https://github.com/postgres/postgres/commit/f68727292ae2e5dcce7d439a897b5dd96c4414c0) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f68727292ae2e5dcce7d439a897b5dd96c4414c0 (https://github.com/postgres/postgres/commit/f68727292ae2e5dcce7d439a897b5dd96c4414c0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2684；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f68727292ae2e5dcce7d439a897b5dd96c4414c0 Fix nullingrels of whole-row references to JOIN USING aliases :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2681,26 +2681,21 @@ transformWholeRowRef(ParseState *pstate, ParseNamespaceItem *nsitem,
 	else
 	{
 		RowExpr    *rowexpr;
-		List	   *fields;
 
 		/*
-		 * We want only as many columns as are listed in p_names->colnames,
-		 * and we should use those names not whatever possibly-aliased names
-		 * are in the RTE.  We needn't worry about marking the RTE for SELECT
-		 * access, as the common columns are surely so marked already.
+		 * We want only the columns listed in p_names->colnames, and we should
+		 * use those names not whatever possibly-aliased names are in the RTE.
+		 * We needn't worry about marking the RTE for SELECT access, as the
+		 * common columns are surely so marked already.
 		 */
-		expandRTE(nsitem->p_rte, nsitem->p_rtindex, sublevels_up,
-				  nsitem->p_returning_type, location, false, NULL, &fields);
 		rowexpr = makeNode(RowExpr);
-		rowexpr->args = list_truncate(fields,
-									  list_length(nsitem->p_names->colnames));
+		rowexpr->args = expandNSItemVars(pstate, nsitem, sublevels_up,
+										 location, NULL);
 		rowexpr->row_typeid = RECORDOID;
 		rowexpr->row_format = COERCE_IMPLICIT_CAST;
 		rowexpr->colnames = copyObject(nsitem->p_names->colnames);
 		rowexpr->location = location;
 
-		/* XXX we ought to mark the row as possibly nullable */
-
 		return (Node *) rowexpr;
 	}
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`copyObject`
- 外部函数：`expandRTE`
- 外部函数：`list_length`
- 外部函数：`list_truncate`
- 外部函数：`makeNode`
- 大写宏：`COERCE_IMPLICIT_CAST`
- 大写宏：`NULL`
- 大写宏：`RECORDOID`
- 大写宏：`RTE`
- 大写宏：`SELECT`
- 大写宏：`XXX`
- 外部类型：`List`
- 外部类型：`Node`
- 外部类型：`RowExpr`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-b40fc55506` → 本草稿移入 `cases/defect/auto-postgres-b40fc55506/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
