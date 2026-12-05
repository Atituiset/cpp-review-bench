# auto-sqlite-5846f7fbfe

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b73de4d96bdeb28c4f91b685e17422efa893ddcf](https://github.com/sqlite/sqlite/commit/b73de4d96bdeb28c4f91b685e17422efa893ddcf) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 88 |
| 编译错误数（gcc syntax-only） | 69（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b73de4d96bdeb28c4f91b685e17422efa893ddcf (https://github.com/sqlite/sqlite/commit/b73de4d96bdeb28c4f91b685e17422efa893ddcf)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 3037；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b73de4d96bdeb28c4f91b685e17422efa893ddcf A GROUP BY or PARTITION BY term in the list on the right of IN is compared as :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2997,7 +2997,9 @@ static int exprScanOperand(Walker *pWalker, Expr *pOp){
 ** The exception for comparisons is a comparison of a GROUP BY term that
 ** has no affinity (an expression, not a column) against a TEXT operand.
 ** TEXT affinity is applied to the term and converts 1 to '1' but 1.0 to
-** '1.0'.
+** '1.0'.  A GROUP BY term in the list on the right of IN is treated as
+** having no affinity, because the affinity of the left operand of IN is
+** applied to every value in that list.
 */
 static int exprGroupByOperandUnsafe(Walker *pWalker, Expr *pExpr){
   int bCmp = 0;       /* True for a comparison operator */
@@ -3034,7 +3036,11 @@ static int exprGroupByOperandUnsafe(Walker *pWalker, Expr *pExpr){
   assert( ExprUseXList(pExpr) );  /* Sub-selects were handled by the caller */
   if( pExpr->x.pList ){
     for(i=0; i<pExpr->x.pList->nExpr; i++){
-      m |= exprScanOperand(pWalker, pExpr->x.pList->a[i].pExpr);
+      int mx = exprScanOperand(pWalker, pExpr->x.pList->a[i].pExpr);
+      /* The values in the list on the right of IN are compared as if
+      ** they had no affinity, even if they are columns. */
+      if( pExpr->op==TK_IN && (mx & GBOP_INEXACT)!=0 ) mx |= GBOP_NOAFF;
+      m |= mx;
     }
   }
   if( (m & GBOP_GROUPBY)==0 ) return 0;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`coalesce`
- 外部函数：`exprGroupByOperandUnsafe`
- 外部函数：`sqlite3AffinityType`
- 外部函数：`sqlite3CheckCollSeq`
- 外部函数：`sqlite3ColumnColl`
- 外部函数：`sqlite3FindCollSeq`
- 外部函数：`sqlite3GetCollSeq`
- 外部函数：`sqlite3IsBinary`
- 外部函数：`sqlite3MemCompare`
- 外部函数：`sqlite3StrICmp`
- 外部函数：`sqlite3ValueFree`
- 外部函数：`sqlite3ValueFromExpr`
- 外部函数：`sqlite3VdbeGetBoundValue`
- 外部函数：`sqlite3VdbeReprepareOnBind`
- 外部函数：`sqlite3WindowCompare`
- 外部函数：`sqlite3_stricmp`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_value_type`
- 外部函数：`strcmp`
- 大写宏：`ALWAYS`
- 大写宏：`ENC`
- 大写宏：`FULL`
- 大写宏：`GROUP`
- 大写宏：`JOIN`
- 大写宏：`NEVER`
- 大写宏：`NUMERIC`
- 大写宏：`REAL`
- 大写宏：`SQLITE_AFF_BLOB`
- 大写宏：`SQLITE_AFF_DEFER`
- 大写宏：`SQLITE_AFF_INTEGER`
- 大写宏：`SQLITE_AFF_NONE`
- 大写宏：`SQLITE_AFF_NUMERIC`
- 大写宏：`SQLITE_AFF_REAL`
- 大写宏：`SQLITE_AFF_TEXT`
- 大写宏：`SQLITE_NOINLINE`
- 大写宏：`SQLITE_OMIT_CAST`
- 大写宏：`SQLITE_OMIT_WINDOWFUNC`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SQLITE_UTF8`
- 大写宏：`TEXT`
- 大写宏：`TK_AGG_COLUMN`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_CAST`
- 大写宏：`TK_COLLATE`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_CONCAT`
- 大写宏：`TK_FUNCTION`
- 大写宏：`TK_IF_NULL_ROW`
- 大写宏：`TK_IN`
- 大写宏：`TK_NULL`
- 大写宏：`TK_RAISE`
- 大写宏：`TK_REGISTER`
- 大写宏：`TK_SELECT`
- 大写宏：`TK_SELECT_COLUMN`
- 大写宏：`TK_STRING`
- 大写宏：`TK_TRIGGER`
- 大写宏：`TK_TRUEFALSE`
- 大写宏：`TK_TRUTH`
- 大写宏：`TK_UPLUS`
- 大写宏：`TK_VARIABLE`
- 大写宏：`TK_VECTOR`
- 大写宏：`USING`
- 大写宏：`UTF`
- 外部类型：`CollSeq`
- 外部类型：`EP_Collate`
- 外部类型：`EP_Commuted`
- 外部类型：`EP_Distinct`
- 外部类型：`EP_FixedCol`
- 外部类型：`EP_IfNullRow`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_Reduced`
- 外部类型：`EP_Skip`
- 外部类型：`EP_TokenOnly`
- 外部类型：`EP_WinFunc`
- 外部类型：`EP_xIsSelect`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`For`
- 外部类型：`Make`
- 外部类型：`Parse`
- 外部类型：`SQLITE_EnableQPSG`
- 外部类型：`Sub`
- 外部类型：`Table`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`True`
- 外部类型：`Use`
- 外部类型：`Walker`
- 外部类型：`is`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5846f7fbfe` → 本草稿移入 `cases/defect/auto-sqlite-5846f7fbfe/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
