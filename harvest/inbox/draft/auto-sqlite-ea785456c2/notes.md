# auto-sqlite-ea785456c2

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#a6a782d4f09418d7067a52a367a155369f9fbb1d](https://github.com/sqlite/sqlite/commit/a6a782d4f09418d7067a52a367a155369f9fbb1d) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a6a782d4f09418d7067a52a367a155369f9fbb1d (https://github.com/sqlite/sqlite/commit/a6a782d4f09418d7067a52a367a155369f9fbb1d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 170；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a6a782d4f09418d7067a52a367a155369f9fbb1d Fix handling of UPSERT targets with more than 64 terms in combination with indexes with repeated columns. Report [bugs:/ :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -80,6 +80,30 @@ Upsert *sqlite3UpsertNew(
   return pNew;
 }
 
+/*
+** Return an expression for column ii of index pIdx, using sCol[2] as
+** scratch space.
+*/
+static Expr *upsertIdxColExpr(Index *pIdx, int ii, Expr *sCol){
+  Expr *pExpr;
+  sCol[0].u.zToken = (char*)pIdx->azColl[ii];
+  if( pIdx->aiColumn[ii]==XN_EXPR ){
+    assert( pIdx->aColExpr!=0 );
+    assert( pIdx->aColExpr->nExpr>ii );
+    assert( pIdx->bHasExpr );
+    pExpr = pIdx->aColExpr->a[ii].pExpr;
+    if( pExpr->op!=TK_COLLATE ){
+      sCol[0].pLeft = pExpr;
+      pExpr = &sCol[0];
+    }
+  }else{
+    sCol[0].pLeft = &sCol[1];
+    sCol[1].iColumn = pIdx->aiColumn[ii];
+    pExpr = &sCol[0];
+  }
+  return pExpr;
+}
+
 /*
 ** Analyze the ON CONFLICT clause described by pUpsert.  Resolve all
 ** symbols in the conflict-target.
@@ -151,9 +175,7 @@ int sqlite3UpsertAnalyzeTarget(
     /* Check for matches against other indexes */
     for(pIdx=pTab->pIndex; pIdx; pIdx=pIdx->pNext){
       int ii, jj, nn;
-      int bHit;              /* Index column matches some target term */
       Bitmask mTarget = 0;   /* Target terms matched by some index column */
-      Bitmask mCol;          /* Target terms matched by index column ii */
       if( !IsUniqueIndex(pIdx) ) continue;
       if( pTarget->nExpr!=pIdx->nKeyCol ) continue;
       if( pIdx->pPartIdxWhere ){
@@ -165,24 +187,9 @@ int sqlite3UpsertAnalyzeTarget(
       }
       nn = pIdx->nKeyCol;
       for(ii=0; ii<nn; ii++){
-        Expr *pExpr;
-        sCol[0].u.zToken = (char*)pIdx->azColl[ii];
-        if( pIdx->aiColumn[ii]==XN_EXPR ){
-          assert( pIdx->aColExpr!=0 );
-          assert( pIdx->aColExpr->nExpr>ii );
-          assert( pIdx->bHasExpr );
-          pExpr = pIdx->aColExpr->a[ii].pExpr;
-          if( pExpr->op!=TK_COLLATE ){
-            sCol[0].pLeft = pExpr;
-            pExpr = &sCol[0];
-          }
-        }else{
-          sCol[0].pLeft = &sCol[1];
-          sCol[1].iColumn = pIdx->aiColumn[ii];
-          pExpr = &sCol[0];
-        }
-        mCol = 0;
-        bHit = 0;
+        Expr *pExpr = upsertIdxColExpr(pIdx, ii, sCol);
+        Bitmask mCol = 0;         /* Target terms matched by index column ii */
+        int bHit = 0;             /* Index column matches some target term */
         for(jj=0; jj<nn; jj++){
           if( sqlite3ExprCompare(0,pTarget->a[jj].pExpr,pExpr,iCursor)<2 ){
             /* Column ii of the index matches column jj of target */
@@ -206,9 +213,27 @@ int sqlite3UpsertAnalyzeTarget(
         ** but some term of the target matches no column of the index.  This
         ** can happen if the index contains the same column twice, as in
         ** UNIQUE(b,b) versus a conflict target of (b,c).  Not a match.
-        ** Only the first BMS terms of the target are checked this way. */
+        ** Only the first BMS terms of the target are checked this way.
+        ** Any remaining terms are checked by the loop below. */
         continue;
       }
+      if( nn>BMS ){
+        /* If there are more than BMS terms in the index/target, then check
+        ** that all target terms that were not checked by the mTarget mask
+        ** above really do map to an index term.  */
+        for(jj=BMS; jj<nn; jj++){
+          Expr *pTargetExpr = pTarget->a[jj].pExpr;
+          for(ii=0; ii<nn; ii++){
+            Expr *pExpr = upsertIdxColExpr(pIdx, ii, sCol);
+            if( sqlite3ExprCompare(0, pTargetExpr, pExpr, iCursor)<2 ){
+              break;
+            }
+          }
+          if( ii==nn ) break;
+        }
+        if( jj<nn ) continue;
+      }
+
       pUpsert->pUpsertIdx = pIdx;
       if( sqlite3UpsertOfIndex(pAll,pIdx)!=pUpsert ){
         /* Really this should be an error.  The isDup ON CONFLICT clause will
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`of`
- 外部函数：`sqlite3ExprCompare`
- 大写宏：`BMS`
- 大写宏：`CONFLICT`
- 大写宏：`TK_COLLATE`
- 大写宏：`UNIQUE`
- 大写宏：`XN_EXPR`
- 外部类型：`Analyze`
- 外部类型：`Bitmask`
- 外部类型：`Check`
- 外部类型：`Column`
- 外部类型：`Expr`
- 外部类型：`Index`
- 外部类型：`Not`
- 外部类型：`Only`
- 外部类型：`Really`
- 外部类型：`Resolve`
- 外部类型：`Target`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Upsert`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-ea785456c2` → 本草稿移入 `cases/defect/auto-sqlite-ea785456c2/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
