# auto-sqlite-9edb5b1eae

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#1f7aae0fce73958fcd6392681c720fc0dcd56466](https://github.com/sqlite/sqlite/commit/1f7aae0fce73958fcd6392681c720fc0dcd56466) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 235 |
| 编译错误数（gcc syntax-only） | 42（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1f7aae0fce73958fcd6392681c720fc0dcd56466 (https://github.com/sqlite/sqlite/commit/1f7aae0fce73958fcd6392681c720fc0dcd56466)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 610；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1f7aae0fce73958fcd6392681c720fc0dcd56466 Invoke the authorizer for the columns compared by the join constraint of a :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -527,6 +527,24 @@ static void clearOuterOnExpr(Expr *p, int iTable){
   sqlite3WalkExpr(&w,p);
 }
 
+/*
+** Return a TK_COLUMN expression for column iCol of the iSrc-th entry of
+** pSrc, for use in the join constraint of a USING clause or NATURAL
+** join, and mark that column as used.  Check with the authorizer that the
+** column may be read, so that the join cannot be used to test the values
+** of a column that the authorizer denies.
+*/
+static Expr *joinColumnExpr(Parse *pParse, SrcList *pSrc, int iSrc, int iCol){
+  Expr *pE = sqlite3CreateColumnExpr(pParse->db, pSrc, iSrc, iCol);
+  sqlite3SrcItemColumnUsed(&pSrc->a[iSrc], iCol);
+#ifndef SQLITE_OMIT_AUTHORIZATION
+  if( pE && pParse->db->xAuth ){
+    sqlite3AuthRead(pParse, pE, pE->y.pTab->pSchema, pSrc);
+  }
+#endif
+  return pE;
+}
+
 /*
 ** This routine processes the join information for a SELECT statement.
 **
@@ -607,7 +625,6 @@ static int sqlite3ProcessJoin(Parse *pParse, Select *p){
     */
     if( pRight->fg.isUsing ){
       IdList *pList = pRight->u3.pUsing;
-      sqlite3 *db = pParse->db;
       assert( pList!=0 );
       for(j=0; j<pList->nId; j++){
         char *zName;     /* Name of the term in the USING clause */
@@ -628,8 +645,7 @@ static int sqlite3ProcessJoin(Parse *pParse, Select *p){
             "not present in both tables", zName);
           return 1;
         }
-        pE1 = sqlite3CreateColumnExpr(db, pSrc, iLeft, iLeftCol);
-        sqlite3SrcItemColumnUsed(&pSrc->a[iLeft], iLeftCol);
+        pE1 = joinColumnExpr(pParse, pSrc, iLeft, iLeftCol);
         if( (pSrc->a[0].fg.jointype & JT_LTORJ)!=0 && pParse->nErr==0 ){
           /* This branch runs if the query contains one or more RIGHT or FULL
           ** JOINs.  If only a single table on the left side of this join
@@ -658,8 +674,7 @@ static int sqlite3ProcessJoin(Parse *pParse, Select *p){
               break;
             }
             pFuncArgs = sqlite3ExprListAppend(pParse, pFuncArgs, pE1);
-            pE1 = sqlite3CreateColumnExpr(db, pSrc, iLeft, iLeftCol);
-            sqlite3SrcItemColumnUsed(&pSrc->a[iLeft], iLeftCol);
+            pE1 = joinColumnExpr(pParse, pSrc, iLeft, iLeftCol);
           }
           if( pFuncArgs ){
             pFuncArgs = sqlite3ExprListAppend(pParse, pFuncArgs, pE1);
@@ -672,8 +687,7 @@ static int sqlite3ProcessJoin(Parse *pParse, Select *p){
           assert( pE1!=0 );
           ExprSetProperty(pE1, EP_CanBeNull);
         }
-        pE2 = sqlite3CreateColumnExpr(db, pSrc, i+1, iRightCol);
-        sqlite3SrcItemColumnUsed(pRight, iRightCol);
+        pE2 = joinColumnExpr(pParse, pSrc, i+1, iRightCol);
         pEq = sqlite3PExpr(pParse, TK_EQ, pE1, pE2);
         assert( pE2!=0 || pEq==0 );
         if( pEq ){
@@ -6119,6 +6133,7 @@ static int resolveFromTermToCte(
     Select *pRecTerm;             /* Left-most recursive term */
     int bMayRecursive;            /* True if compound joined by UNION [ALL] */
     With *pSavedWith;             /* Initial value of pParse->pWith */
+    const char *zSavedAuthContext;  /* Initial value of zAuthContext */
     int iRecTab = -1;             /* Cursor for recursive table */
     CteUse *pCteUse;
 
@@ -6213,6 +6228,8 @@ static int resolveFromTermToCte(
     pCte->zCteErr = "circular reference: %s";
     pSavedWith = pParse->pWith;
     pParse->pWith = pWith;
+    zSavedAuthContext = pParse->zAuthContext;
+    pParse->zAuthContext = pFrom->zName;
     if( pSel->selFlags & SF_Recursive ){
       int rc;
       assert( pRecTerm!=0 );
@@ -6236,11 +6253,13 @@ static int resolveFromTermToCte(
       pRecTerm->pWith = 0;
       if( rc ){
         pParse->pWith = pSavedWith;
+        pParse->zAuthContext = zSavedAuthContext;
         return 2;
       }
     }else{
       if( selectExpanderWalk(pWalker, pSel) ){
         pParse->pWith = pSavedWith;
+        pParse->zAuthContext = zSavedAuthContext;
         return 2;
       }
     }
@@ -6258,6 +6277,7 @@ static int resolveFromTermToCte(
             pC
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3DbStrDup`
- 外部函数：`sqlite3ErrorMsg`
- 外部函数：`sqlite3IdListAppend`
- 外部函数：`sqlite3StrICmp`
- 外部函数：`sqlite3StrIHash`
- 外部函数：`sqlite3WalkExpr`
- 外部函数：`table`
- 大写宏：`AND`
- 大写宏：`FROM`
- 大写宏：`JT_NATURAL`
- 大写宏：`JT_OUTER`
- 大写宏：`NATURAL`
- 大写宏：`NEVER`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_TABLE_COLUMN_HASH_SZ`
- 大写宏：`USING`
- 大写宏：`WHERE`
- 外部类型：`All`
- 外部类型：`Array`
- 外部类型：`Both`
- 外部类型：`Column`
- 外部类型：`Create`
- 外部类型：`Do`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_NoReduce`
- 外部类型：`EP_OuterON`
- 外部类型：`EP_Reduced`
- 外部类型：`EP_TokenOnly`
- 外部类型：`Example`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`IdList`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Index`
- 外部类型：`Last`
- 外部类型：`Left`
- 外部类型：`Loop`
- 外部类型：`Name`
- 外部类型：`No`
- 外部类型：`Parse`
- 外部类型：`Report`
- 外部类型：`Right`
- 外部类型：`See`
- 外部类型：`Select`
- 外部类型：`SrcItem`
- 外部类型：`SrcList`
- 外部类型：`Stepping`
- 外部类型：`Table`
- 外部类型：`This`
- 外部类型：`True`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-9edb5b1eae` → 本草稿移入 `cases/defect/auto-sqlite-9edb5b1eae/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
