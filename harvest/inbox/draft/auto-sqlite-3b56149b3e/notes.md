# auto-sqlite-3b56149b3e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#7956863473965fc88dfba2d646e7f9d089e46a5b](https://github.com/sqlite/sqlite/commit/7956863473965fc88dfba2d646e7f9d089e46a5b) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 48 |
| 编译错误数（gcc syntax-only） | 88（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7956863473965fc88dfba2d646e7f9d089e46a5b (https://github.com/sqlite/sqlite/commit/7956863473965fc88dfba2d646e7f9d089e46a5b)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 4536；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7956863473965fc88dfba2d646e7f9d089e46a5b Fix two obscure problems associated with FULL JOIN USING where the column :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -177,7 +177,9 @@ int sqlite3ExprDataType(const Expr *pExpr){
 */
 int sqlite3ExprTextMayBeNumeric(const Expr *pExpr){
   if( sqlite3ExprDataType(pExpr) & 0x01 ) return 1;
-  pExpr = sqlite3ExprSkipCollate((Expr*)pExpr);
+  while( pExpr->op==TK_COLLATE || pExpr->op==TK_IF_NULL_ROW ){
+    pExpr = pExpr->pLeft;
+  }
   if( pExpr->op==TK_COLUMN ){
     assert( ExprUseYTab(pExpr) && pExpr->y.pTab!=0 );
     /* A rowid is numeric, so sqlite3ExprDataType() has already returned. */
@@ -4533,9 +4535,10 @@ static void sqlite3ExprCodeIN(
     */
     if( nVector==1 ){
       char aff = zAff[0];
-      if( aff>=SQLITE_AFF_TEXT && aff!=sqlite3ExprAffinity(pLeft) ){
-        /* The OP_Affinity below may change the value. In this case, create a
-        ** copy of rLhs to run OP_Affinity on, in case the original register
+      if( aff>=SQLITE_AFF_TEXT ){
+        /* The OP_Affinity below may change the value, even if pLeft has the
+        ** same affinity, as with the USING column of a FULL JOIN.  So run
+        ** OP_Affinity on a copy of rLhs, in case the original register
         ** is used again (e.g. if it is TK_AGG_COLUMN).  */
         int rTmp = sqlite3GetTempReg(pParse);
         sqlite3VdbeAddOp3(v, OP_Copy, rLhs, rTmp, 0);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`again`
- 外部函数：`assert`
- 外部函数：`coalesce`
- 外部函数：`sqlite3AffinityType`
- 外部函数：`sqlite3ExprSkipCollate`
- 外部函数：`sqlite3VdbeAddOp3`
- 大写宏：`FULL`
- 大写宏：`JOIN`
- 大写宏：`NEVER`
- 大写宏：`NUMERIC`
- 大写宏：`REAL`
- 大写宏：`SQLITE_AFF_DEFER`
- 大写宏：`SQLITE_AFF_INTEGER`
- 大写宏：`SQLITE_AFF_NUMERIC`
- 大写宏：`SQLITE_AFF_REAL`
- 大写宏：`SQLITE_AFF_TEXT`
- 大写宏：`SQLITE_OMIT_CAST`
- 大写宏：`TK_AGG_COLUMN`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_BLOB`
- 大写宏：`TK_CASE`
- 大写宏：`TK_CAST`
- 大写宏：`TK_COLLATE`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_CONCAT`
- 大写宏：`TK_FUNCTION`
- 大写宏：`TK_IF_NULL_ROW`
- 大写宏：`TK_NULL`
- 大写宏：`TK_REGISTER`
- 大写宏：`TK_SELECT`
- 大写宏：`TK_SELECT_COLUMN`
- 大写宏：`TK_STRING`
- 大写宏：`TK_UPLUS`
- 大写宏：`TK_VARIABLE`
- 大写宏：`TK_VECTOR`
- 大写宏：`USING`
- 外部类型：`EP_IfNullRow`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_Skip`
- 外部类型：`End`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`In`
- 外部类型：`OP_Affinity`
- 外部类型：`OP_Copy`
- 外部类型：`Parse`
- 外部类型：`Table`
- 外部类型：`The`
- 外部类型：`Use`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3b56149b3e` → 本草稿移入 `cases/defect/auto-sqlite-3b56149b3e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
