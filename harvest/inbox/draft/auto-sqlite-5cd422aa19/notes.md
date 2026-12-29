# auto-sqlite-5cd422aa19

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#d702588c9c64e52ef61ca016a58c898cf0e53faf](https://github.com/sqlite/sqlite/commit/d702588c9c64e52ef61ca016a58c898cf0e53faf) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d702588c9c64e52ef61ca016a58c898cf0e53faf (https://github.com/sqlite/sqlite/commit/d702588c9c64e52ef61ca016a58c898cf0e53faf)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 974；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d702588c9c64e52ef61ca016a58c898cf0e53faf Fix a use-after-free in the previous check-in: :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -951,6 +951,20 @@ static void selectWindowRewriteEList(
   *ppSub = sRewrite.pSub;
 }
 
+/*
+** If pExpr, ignoring any COLLATE and likely() operators, is an integer
+** constant, change it into a NULL.
+*/
+static void windowIntToNull(Expr *pExpr){
+  int iDummy;
+  Expr *pSub = sqlite3ExprSkipCollateAndLikely(pExpr);
+  if( sqlite3ExprIsInteger(pSub, &iDummy, 0, 0) ){
+    pSub->op = TK_NULL;
+    pSub->flags &= ~(EP_IntValue|EP_IsTrue|EP_IsFalse);
+    pSub->u.zToken = 0;
+  }
+}
+
 /*
 ** Append a copy of each expression in expression-list pAppend to
 ** expression list pList. Return a pointer to the result list.
@@ -971,16 +985,7 @@ static ExprList *exprListAppendList(
         sqlite3ExprDelete(db, pDup);
         break;
       }
-      if( bIntToNull ){
-        int iDummy;
-        Expr *pSub;
-        pSub = sqlite3ExprSkipCollateAndLikely(pDup);
-        if( sqlite3ExprIsInteger(pSub, &iDummy, 0, 0) ){
-          pSub->op = TK_NULL;
-          pSub->flags &= ~(EP_IntValue|EP_IsTrue|EP_IsFalse);
-          pSub->u.zToken = 0;
-        }
-      }
+      if( bIntToNull ) windowIntToNull(pDup);
       pList = sqlite3ExprListAppend(pParse, pList, pDup);
       if( pList ) pList->a[nInit+i].fg.sortFlags = pAppend->a[i].fg.sortFlags;
     }
@@ -1040,7 +1045,7 @@ int sqlite3WindowRewrite(Parse *pParse, Select *p){
     Select *pSub = 0;             /* The subquery */
     SrcList *pSrc = p->pSrc;
     Expr *pWhere = p->pWhere;
-    ExprList *pGroupBy = 0;       /* GROUP BY clause for sub-query */
+    ExprList *pGroupBy = p->pGroupBy;
     Expr *pHaving = p->pHaving;
     ExprList *pSort = 0;
 
@@ -1066,10 +1071,15 @@ int sqlite3WindowRewrite(Parse *pParse, Select *p){
       sqlite3WalkExprList(&w, p->pOrderBy);
     }
 
-    /* Create the GROUP BY clause for the sub-select using exprListAppendList()
-    ** so that integer constances are converted to NULL.  */
-    pGroupBy = exprListAppendList(pParse, 0, p->pGroupBy, 1);
-    sqlite3ExprListDelete(db, p->pGroupBy);
+    /* Change integer constants in the GROUP BY clause into NULLs, so that
+    ** they are not taken as column numbers when the GROUP BY is moved into
+    ** the sub-select.  */
+    if( pGroupBy ){
+      int i;
+      for(i=0; i<pGroupBy->nExpr; i++){
+        windowIntToNull(pGroupBy->a[i].pExpr);
+      }
+    }
 
     p->pSrc = 0;
     p->pWhere = 0;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3ExprDelete`
- 外部函数：`sqlite3ExprDup`
- 外部函数：`sqlite3ExprIsInteger`
- 外部函数：`sqlite3ExprListAppend`
- 外部函数：`sqlite3ExprListDelete`
- 外部函数：`sqlite3ExprSkipCollateAndLikely`
- 外部函数：`sqlite3WalkExprList`
- 大写宏：`GROUP`
- 大写宏：`NULL`
- 大写宏：`TK_NULL`
- 外部类型：`Append`
- 外部类型：`Create`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_IsFalse`
- 外部类型：`EP_IsTrue`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`List`
- 外部类型：`Might`
- 外部类型：`Parse`
- 外部类型：`Parsing`
- 外部类型：`Return`
- 外部类型：`Select`
- 外部类型：`SrcList`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5cd422aa19` → 本草稿移入 `cases/defect/auto-sqlite-5cd422aa19/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
