# auto-sqlite-5a6d27565f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#68e375825d049c95ee942dd25cc4832fae132741](https://github.com/sqlite/sqlite/commit/68e375825d049c95ee942dd25cc4832fae132741) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 19 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #68e375825d049c95ee942dd25cc4832fae132741 (https://github.com/sqlite/sqlite/commit/68e375825d049c95ee942dd25cc4832fae132741)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 812；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 68e375825d049c95ee942dd25cc4832fae132741 Preserve subtypes returned by aggregate functions when such functions are moved into sub-selects by the window-function  :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -743,6 +743,37 @@ struct WindowRewrite {
   Select *pSubSelect;             /* Current sub-select, if any */
 };
 
+/*
+** Return the index of the column of the sub-select expression list
+** p->pSub that holds the value of expression pExpr, appending a new
+** column if required. Or, if bSubtype is true, of the column that holds 
+** the subtype of pExpr. Return -1 if an OOM occurs.
+*/
+static int windowSubColumn(
+  Parse *pParse,
+  struct WindowRewrite *p,
+  Expr *pExpr,
+  int bSubtype
+){
+  Expr *pDup;
+  if( p->pSub ){
+    int i;
+    for(i=0; i<p->pSub->nExpr; i++){
+      Expr *pE = p->pSub->a[i].pExpr;
+      if( bSubtype ){
+        if( pE->op!=TK_SUBTYPE ) continue;
+        pE = pE->pLeft;
+      }
+      if( 0==sqlite3ExprCompare(0, pE, pExpr, -1) ) return i;
+    }
+  }
+  pDup = sqlite3ExprDup(pParse->db, pExpr, 0);
+  if( pDup && pDup->op==TK_AGG_FUNCTION ) pDup->op = TK_FUNCTION;
+  if( bSubtype ) pDup = sqlite3PExpr(pParse, TK_SUBTYPE, pDup, 0);
+  p->pSub = sqlite3ExprListAppend(pParse, p->pSub, pDup);
+  return p->pSub ? p->pSub->nExpr-1 : -1;
+}
+
 /*
 ** Callback function used by selectWindowRewriteEList(). If necessary,
 ** this function appends to the output expression-list and updates
@@ -796,38 +827,57 @@ static int selectWindowRewriteExprCb(Walker *pWalker, Expr *pExpr){
     case TK_IF_NULL_ROW:
     case TK_AGG_FUNCTION:
     case TK_COLUMN: {
-      int iCol = -1;
-      if( pParse->db->mallocFailed ) return WRC_Abort;
-      if( p->pSub ){
-        int i;
-        for(i=0; i<p->pSub->nExpr; i++){
-          if( 0==sqlite3ExprCompare(0, p->pSub->a[i].pExpr, pExpr, -1) ){
-            iCol = i;
-            break;
-          }
-        }
-      }
-      if( iCol<0 ){
-        Expr *pDup = sqlite3ExprDup(pParse->db, pExpr, 0);
-        if( pDup && pDup->op==TK_AGG_FUNCTION ) pDup->op = TK_FUNCTION;
-        p->pSub = sqlite3ExprListAppend(pParse, p->pSub, pDup);
-      }
+      sqlite3 *db = pParse->db;
+      int iCol;
+      int iSubCol = -1;
+      int bSubtype;
+      if( db->mallocFailed ) return WRC_Abort;
+
+      /* If pExpr is an argument to a function that uses subtypes, and
+      ** pExpr may itself return a value with a subtype, then the subtype
+      ** must be carried through the sub-select and the ephemeral table
+      ** used to buffer its rows, as records do not store subtypes.
+      ** Do this by adding a second column to the sub-select that
+      ** returns the subtype of pExpr as an integer, and having the outer
+      ** query restore it using a TK_SUBTYPE node.
+      ** Bug sqlite.org/bugs/forumpost/afc4ab67b1. */
+      bSubtype = ExprHasProperty(pExpr, EP_SubtArg)
+              && sqlite3ExprCanReturnSubtype(pParse, pExpr);
+
+      iCol = windowSubColumn(pParse, p, pExpr, 0);
+      if( bSubtype ) iSubCol = windowSubColumn(pParse, p, pExpr, 1);
+      if( db->mallocFailed ) return WRC_Abort;
       if( p->pSub ){
         int f = pExpr->flags & (EP_Collate|EP_OuterON|EP_InnerON);
         int iJoin = pExpr->w.iJoin;
 
         assert( ExprHasProperty(pExpr, EP_Static)==0 );
         ExprSetProperty(pExpr, EP_Static);
-        sqlite3ExprDelete(pParse->db, pExpr);
+        sqlite3ExprDelete(db, pExpr);
         ExprClearProperty(pExpr, EP_Static);
         memset(pExpr, 0, sizeof(Expr));
 
         pExpr->op = TK_COLUMN;
-        pExpr->iColumn = (iCol<0 ? p->pSub->nExpr-1: iCol);
+        pExpr->iColumn = iCol;
         pExpr->iTable = p->pWin->iEphCsr;
         pExpr->y.pTab = p->pTab;
         pExpr->flags = f;
         if( (f & (EP_OuterON|EP_InnerON)) ) pExpr->w.iJoin = iJoin;
+
+        if( bSubtype ){
+          /* Transform pExpr to TK_SUBTYPE(<value>, <subtype>) */
+          Expr *pVal = sqlite3ExprDup(db, pExpr, 0);
+          Expr *pSubtype = sqlite3ExprDup(db, pExpr, 0);
+          Expr *pNew;
+          if( pSubtype ) pSubtype->iColumn = iSubCol;
+          pNew = sqlite3PExpr(pParse, TK_SUBTYPE, pVal, pSubtype);
+          if( pNew==0 ) return WR
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memset`
- 外部函数：`selectWindowRewriteEList`
- 外部函数：`sqlite3ExprCompare`
- 外部函数：`sqlite3ExprDelete`
- 外部函数：`sqlite3ExprDup`
- 外部函数：`sqlite3ExprListAppend`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_FUNCTION`
- 大写宏：`TK_IF_NULL_ROW`
- 外部类型：`Callback`
- 外部类型：`Current`
- 外部类型：`EP_Collate`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_OuterON`
- 外部类型：`EP_Static`
- 外部类型：`Expr`
- 外部类型：`If`
- 外部类型：`Select`
- 外部类型：`WRC_Abort`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5a6d27565f` → 本草稿移入 `cases/defect/auto-sqlite-5a6d27565f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
