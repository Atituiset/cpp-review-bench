# auto-sqlite-697bd4a80f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f83cc787f970073a9365126e68e329aace775259](https://github.com/sqlite/sqlite/commit/f83cc787f970073a9365126e68e329aace775259) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 234 |
| 编译错误数（gcc syntax-only） | 42（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f83cc787f970073a9365126e68e329aace775259 (https://github.com/sqlite/sqlite/commit/f83cc787f970073a9365126e68e329aace775259)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 6044；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f83cc787f970073a9365126e68e329aace775259 Minor tweaks so that builds finish with -DSQLITE_OMIT_CTES or :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5975,6 +5975,9 @@ static int cannotBeFunction(Parse *pParse, SrcItem *pFrom){
   return 0;
 }
 
+/* Foward declaration */
+static int selectExpanderWalk(Walker*, Select*);
+
 #ifndef SQLITE_OMIT_CTE
 /*
 ** Argument pWith (which may be NULL) points to a linked list of nested
@@ -6041,8 +6044,6 @@ With *sqlite3WithPush(Parse *pParse, With *pWith, u8 bFree){
   return pWith;
 }
 
-static int selectExpanderWalk(Walker*, Select*);
-
 /*
 ** This function checks to see if argument pFrom refers to a CTE declared by
 ** a WITH clause on the stack currently maintained by the parser (on the
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`coalesce`
- 外部函数：`either`
- 外部函数：`int`
- 外部函数：`memset`
- 外部函数：`or`
- 外部函数：`qualifier`
- 外部函数：`resolveFromTermToCte`
- 外部函数：`searchWith`
- 外部函数：`sqlite3ColumnPropertiesFromName`
- 外部函数：`sqlite3CreateColumnExpr`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3DbMallocZero`
- 外部函数：`sqlite3DbStrDup`
- 外部函数：`sqlite3ErrorMsg`
- 外部函数：`sqlite3Expr`
- 外部函数：`sqlite3ExprAnd`
- 外部函数：`sqlite3ExprFunction`
- 外部函数：`sqlite3ExprListAppend`
- 外部函数：`sqlite3ExprListDelete`
- 外部函数：`sqlite3ExprSetErrorOffset`
- 外部函数：`sqlite3ExprSkipCollateAndLikely`
- 外部函数：`sqlite3FixTriggerStep`
- 外部函数：`sqlite3HashClear`
- 外部函数：`sqlite3HashFind`
- 外部函数：`sqlite3HashInit`
- 外部函数：`sqlite3HashInsert`
- 外部函数：`sqlite3IdListAppend`
- 外部函数：`sqlite3IdListIndex`
- 外部函数：`sqlite3IsTrueOrFalse`
- 外部函数：`sqlite3Isdigit`
- 外部函数：`sqlite3LocateTableItem`
- 外部函数：`sqlite3LogEst`
- 外部函数：`sqlite3MPrintf`
- 外部函数：`sqlite3MatchEName`
- 外部函数：`sqlite3OomFault`
- 外部函数：`sqlite3PExpr`
- 外部函数：`sqlite3ParserAddCleanup`
- 外部函数：`sqlite3ProgressCheck`
- 外部函数：`sqlite3RenameTokenRemap`
- 外部函数：`sqlite3RowidAlias`
- 外部函数：`sqlite3SchemaToIndex`
- 外部函数：`sqlite3SelectPrep`
- 外部函数：`sqlite3SrcItemAttachSubquery`
- 外部函数：`sqlite3SrcListAppendFromTerm`
- 外部函数：`sqlite3SrcListAssignCursors`
- 外部函数：`sqlite3SrcListDelete`
- 外部函数：`sqlite3StrICmp`
- 外部函数：`sqlite3StrIHash`
- 外部函数：`sqlite3Strlen30`
- 外部函数：`sqlite3TreeViewSelect`
- 外部函数：`sqlite3ViewGetColumnNames`
- 外部函数：`sqlite3WalkSelect`
- 外部函数：`sqlite3_randomness`
- 外部函数：`testcase`
- 外部函数：`void`
- 大写宏：`ALL`
- 大写宏：`ALWAYS`
- 大写宏：`AND`
- 大写宏：`COLFLAG_NOEXPAND`
- 大写宏：`COLLATE`
- 大写宏：`CTE`
- 大写宏：`ENAME_NAME`
- 大写宏：`ENAME_ROWID`
- 大写宏：`ENAME_TAB`
- 大写宏：`FROM`
- 大写宏：`FULL`
- 大写宏：`INDEXED`
- 大写宏：`INNER`
- 大写宏：`IN_RENAME_OBJECT`
- 大写宏：`JOIN`
- 大写宏：`JT_LEFT`
- 大写宏：`JT_LTORJ`
- 大写宏：`JT_NATURAL`
- 大写宏：`JT_OUTER`
- 大写宏：`LEFT`
- 大写宏：`NATURAL`
- 大写宏：`NEVER`
- 大写宏：`NULL`
- 大写宏：`OK_IF_ALWAYS_TRUE`
- 大写宏：`OOM`
- 大写宏：`ORDER`
- 大写宏：`OUT`
- 大写宏：`RIGHT`
- 大写宏：`ROWID`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_AFF_DEFER`
- 大写宏：`SQLITE_ALLOW_ROWID_IN_VIEW`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_LIMIT_COLUMN`
- 大写宏：`SQLITE_LIMIT_CTES`
- 大写宏：`SQLITE_LIMIT_EXPR_DEPTH`
- 大写宏：`SQLITE_MAX_EXPR_DEPTH`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_OMIT_CTE`
- 大写宏：`SQLITE_OMIT_SUBQUERY`
- 大写宏：`SQLITE_OMIT_VIEW`
- 大写宏：`SQLITE_OMIT_VIRTUALTABLE`
- 大写宏：`SQLITE_OMIT_WINDOWFUNC`
- 大写宏：`SQLITE_PREPARE_FROM_DDL`
- 大写宏：`SZ_WITH`
- 大写宏：`TABLE`
- 大写宏：`TABTYP_VIEW`
- 大写宏：`TK_ALL`
- 大写宏：`TK_ASTERISK`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_DOT`
- 大写宏：`TK_EQ`
- 大写宏：`TK_ID`
- 大写宏：`TK_SELECT`
- 大写宏：`TK_UNION`
- 大写宏：`TREETRACE`
- 大写宏：`TREETRACE_ENABLED`
- 大写宏：`UNION`
- 大写宏：`UPDATE`
- 大写宏：`USING`
- 大写宏：`WHERE`
- 大写宏：`WITH`
- 外部类型：`Add`
- 外部类型：`After`
- 外部类型：`All`
- 外部类型：`An`
- 外部类型：`And`
- 外部类型：`Argument`
- 外部类型：`Arguments`
- 外部类型：`Array`
- 外部类型：`Both`
- 外部类型：`But`
- 外部类型：`CTEs`
- 外部类型：`Check`
- 外部类型：`Column`
- 外部类型：`Convert`
- 外部类型：`Count`
- 外部类型：`Create`
- 外部类型：`Cte`
- 外部类型：`CteUse`
- 外部类型：`Current`
- 外部类型：`Cursor`
- 外部类型：`Database`
- 外部类型：`Do`
- 外部类型：`EP_CanBeNull`
- 外部类型：`EP_Collate`
- 外部类型：`EP_HasFunc`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_NoReduce`
- 外部类型：`EP_OuterON`
- 外部类型：`EP_Reduced`
- 外部类型：`EP_Subquery`
- 外部类型：`EP_TokenOnly`
- 外部类型：`Equality`
- 外部类型：`Example`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`ExprList_item`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Get`
- 外部类型：`Hash`
- 外部类型：`How`
- 外部类型：`IdList`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`In`
- 外部类型：`Index`
- 外部类型：`Initial`
- 外部类型：`It`
- 外部类型：`JOINs`
- 外部类型：`Last`
- 外部类型：`Leave`
- 外部类型：`Left`
- 外部类型：`Legacy`
- 外部类型：`Locate`
- 外部类型：`Look`
- 外部类型：`Looking`
- 外部类型：`Loop`
- 外部类型：`Make`
- 外部类型：`Matched`
- 外部类型：`Name`
- 外部类型：`Newly`
- 外部类型：`No`
- 外部类型：`Number`
- 外部类型：`Parse`
- 外部类型：`Parsing`
- 外部类型：`Prior`
- 外部类型：`Process`
- 外部类型：`Raise`
- 外部类型：`Reference`
- 外部类型：`Renumber`
- 外部类型：`Report`
- 外部类型：`Result`
- 外部类型：`Right`
- 外部类型：`SF_ComplexResult`
- 外部类型：`SF_Compound`
- 外部类型：`SF_Converted`
- 外部类型：`SF_CopyCte`
- 外部类型：`SF_Distinct`
- 外部类型：`SF_Expanded`
- 外部类型：`SF_IncludeHidden`
- 外部类型：`SF_NestedFrom`
- 外部类型：`SF_OnToWhere`
- 外部类型：`SF_Recursive`
- 外部类型：`SF_View`
- 外部类型：`SQLITE_EnableView`
- 外部类型：`SQLITE_FullColNames`
- 外部类型：`SQLITE_ShortColNames`
- 外部类型：`SQLITE_TrustedSchema`
- 外部类型：`SQLITE_VTABRISK_High`
- 外部类型：`SQLITE_VTABRISK_Normal`
- 外部类型：`SQLite`
- 外部类型：`Schema`
- 外部类型：`See`
- 外部类型：`Select`
- 外部类型：`Set`
- 外部类型：`Size`
- 外部类型：`SrcItem`
- 外部类型：`SrcItems`
- 外部类型：`SrcList`
- 外部类型：`Success`
- 外部类型：`TF_Ephemeral`
- 外部类型：`TF_NoVisibleRowid`
- 外部类型：`Table`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Token`
- 外部类型：`True`
- 外部类型：`Turn`
- 外部类型：`Use`
- 外部类型：`VIEWs`
- 外部类型：`ViewCanHaveRowid`
- 外部类型：`WRC_Abort`
- 外部类型：`WRC_Continue`
- 外部类型：`WRC_Prune`
- 外部类型：`Walker`
- 外部类型：`We`
- 外部类型：`With`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-697bd4a80f` → 本草稿移入 `cases/defect/auto-sqlite-697bd4a80f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
