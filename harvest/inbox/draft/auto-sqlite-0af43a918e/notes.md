# auto-sqlite-0af43a918e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#3dd3417a3fe0ed4eb02079b7174cc1fa220bee50](https://github.com/sqlite/sqlite/commit/3dd3417a3fe0ed4eb02079b7174cc1fa220bee50) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #3dd3417a3fe0ed4eb02079b7174cc1fa220bee50 (https://github.com/sqlite/sqlite/commit/3dd3417a3fe0ed4eb02079b7174cc1fa220bee50)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 1356；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 3dd3417a3fe0ed4eb02079b7174cc1fa220bee50 Allow WINDOW definitions to refer to windows declared later in the list, as well as earlier, as postgres does. Fix for r :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -676,9 +676,11 @@ void sqlite3WindowUpdate(
     pWin->eEnd = p->eEnd;
     pWin->eFrmType = p->eFrmType;
     pWin->eExclude = p->eExclude;
-  }else{
-    sqlite3WindowChain(pParse, pWin, pList);
+    pWin->zBase = sqlite3DbStrDup(pParse->db, p->zBase);
   }
+
+  if( sqlite3WindowChain(pParse, pWin, pList) ) return;
+
   if( (pWin->eFrmType==TK_RANGE)
    && (pWin->pStart || pWin->pEnd)
    && (pWin->pOrderBy==0 || pWin->pOrderBy->nExpr!=1)
@@ -1338,41 +1340,65 @@ Window *sqlite3WindowAssemble(
 }
 
 /*
-** Window *pWin has just been created from a WINDOW clause. Token pBase
-** is the base window. Earlier windows from the same WINDOW clause are
-** stored in the linked list starting at pWin->pNextWin. This function
-** either updates *pWin according to the base specification, or else
-** leaves an error in pParse.
+** Window pWin is to be used as the OVER() clause for some windowing 
+** function in the current query. Windows from the WINDOW clause of the
+** same query are stored in linked list pList. This function updates
+** according to any chained window specifications and return SQLITE_OK, or 
+** else leaves an error in pParse and returns SQLITE_ERROR.
 */
-void sqlite3WindowChain(Parse *pParse, Window *pWin, Window *pList){
-  if( pWin->zBase ){
+int sqlite3WindowChain(Parse *pParse, Window *pWin, Window *pList){
+  Window *p = pList;
+
+  /* Count the number of windows in the SELECT statement. If we follow a
+  ** chain longer than this, then it must be recursive - an error. */
+  int nMax = 1;
+  while( p ){
+    nMax++;
+    p = p->pNextWin;
+  }
+
+  while( pWin->zBase ){
+    int n = 0;
     sqlite3 *db = pParse->db;
-    Window *pExist = windowFind(pParse, pList, pWin->zBase);
-    if( pExist ){
+    p = pWin;
+    while( p->zBase ){
       const char *zErr = 0;
+      Window *pExist = windowFind(pParse, pList, p->zBase);
+      if( pExist==0 ) return SQLITE_ERROR;
+      if( pExist->zBase ){
+        p = pExist;
+        if( (++n)>nMax ){
+          sqlite3ErrorMsg(pParse, "recursive window chain");
+          return SQLITE_ERROR;
+        }
+        continue;
+      }
+
       /* Check for errors */
-      if( pWin->pPartition ){
+      if( p->pPartition ){
         zErr = "PARTITION clause";
-      }else if( pExist->pOrderBy && pWin->pOrderBy ){
+      }else if( pExist->pOrderBy && p->pOrderBy ){
         zErr = "ORDER BY clause";
       }else if( pExist->bImplicitFrame==0 ){
         zErr = "frame specification";
       }
       if( zErr ){
         sqlite3ErrorMsg(pParse,
-            "cannot override %s of window: %s", zErr, pWin->zBase
+            "cannot override %s of window: %s", zErr, p->zBase
         );
+        return SQLITE_ERROR;
       }else{
-        pWin->pPartition = sqlite3ExprListDup(db, pExist->pPartition, 0);
+        p->pPartition = sqlite3ExprListDup(db, pExist->pPartition, 0);
         if( pExist->pOrderBy ){
-          assert( pWin->pOrderBy==0 );
-          pWin->pOrderBy = sqlite3ExprListDup(db, pExist->pOrderBy, 0);
+          assert( p->pOrderBy==0 );
+          p->pOrderBy = sqlite3ExprListDup(db, pExist->pOrderBy, 0);
         }
-        sqlite3DbFree(db, pWin->zBase);
-        pWin->zBase = 0;
+        sqlite3DbFree(db, p->zBase);
+        p->zBase = 0;
       }
     }
   }
+  return SQLITE_OK;
 }
 
 /*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3ErrorMsg`
- 外部函数：`sqlite3ExprListDup`
- 外部函数：`sqlite3StrICmp`
- 大写宏：`ORDER`
- 大写宏：`PARTITION`
- 大写宏：`TK_RANGE`
- 大写宏：`WINDOW`
- 外部类型：`Check`
- 外部类型：`Earlier`
- 外部类型：`Parse`
- 外部类型：`This`
- 外部类型：`Token`
- 外部类型：`Window`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0af43a918e` → 本草稿移入 `cases/defect/auto-sqlite-0af43a918e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
