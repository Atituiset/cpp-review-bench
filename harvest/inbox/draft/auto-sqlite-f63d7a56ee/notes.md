# auto-sqlite-f63d7a56ee

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#932afe8238c0ff7c665c6ec16d75119a6b361a18](https://github.com/sqlite/sqlite/commit/932afe8238c0ff7c665c6ec16d75119a6b361a18) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 37 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #932afe8238c0ff7c665c6ec16d75119a6b361a18 (https://github.com/sqlite/sqlite/commit/932afe8238c0ff7c665c6ec16d75119a6b361a18)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 3004；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 932afe8238c0ff7c665c6ec16d75119a6b361a18 Use sqlite3_result_pointer()/value_pointer() to pass the fts5 table pointer to the fts5vocab module. Report [bugs:/info/ :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -78,7 +78,6 @@ struct Fts5TransactionState {
 struct Fts5Global {
   fts5_api api;                   /* User visible part of object (see fts5.h) */
   sqlite3 *db;                    /* Associated database connection */ 
-  i64 iNextId;                    /* Used to allocate unique cursor ids */
   Fts5Auxiliary *pAux;            /* First in list of all aux. functions */
   Fts5TokenizerModule *pTok;      /* First in list of all tokenizer modules */
   Fts5TokenizerModule *pDfltTok;  /* Default tokenizer module */
@@ -193,7 +192,9 @@ struct Fts5Sorter {
 **
 ** iSpecial:
 **   If this is a 'special' query (refer to function fts5SpecialMatch()), 
-**   then this variable contains the result of the query. 
+**   then this variable contains the result of the query. Except, if the
+**   query is '*id', then this is set to -1 and the result is a pointer to 
+**   the Fts5Table object, passed using sqlite3_result_pointer().
 **
 ** iFirstRowid, iLastRowid:
 **   These variables are only used for FTS5_PLAN_MATCH cursors. Assuming the
@@ -211,7 +212,6 @@ struct Fts5Cursor {
   sqlite3_vtab_cursor base;       /* Base class used by SQLite core */
   Fts5Cursor *pNext;              /* Next cursor in Fts5Cursor.pCsr list */
   int *aColumnSize;               /* Values for xColumnSize() */
-  i64 iCsrId;                     /* Cursor id */
 
   /* Zero from this point onwards on cursor reset */
   int ePlan;                      /* FTS5_PLAN_XXX value */
@@ -836,7 +836,6 @@ static int fts5OpenMethod(sqlite3_vtab *pVTab, sqlite3_vtab_cursor **ppCsr){
       pCsr->aColumnSize = (int*)&pCsr[1];
       pCsr->pNext = pGlobal->pCsr;
       pGlobal->pCsr = pCsr;
-      pCsr->iCsrId = ++pGlobal->iNextId;
     }else{
       rc = SQLITE_NOMEM;
     }
@@ -1209,7 +1208,7 @@ static int fts5SpecialMatch(
     pCsr->iSpecial = sqlite3Fts5IndexReads(pTab->p.pIndex);
   }
   else if( n==2 && 0==sqlite3_strnicmp("id", z, n) ){
-    pCsr->iSpecial = pCsr->iCsrId;
+    pCsr->iSpecial = -1;
   }
   else{
     /* An unrecognized directive. Return an error message. */
@@ -2998,14 +2997,6 @@ static void fts5ApiInvoke(
   pCsr->pAux = 0;
 }
 
-static Fts5Cursor *fts5CursorFromCsrid(Fts5Global *pGlobal, i64 iCsrId){
-  Fts5Cursor *pCsr;
-  for(pCsr=pGlobal->pCsr; pCsr; pCsr=pCsr->pNext){
-    if( pCsr->iCsrId==iCsrId ) break;
-  }
-  return pCsr;
-}
-
 /*
 ** Parameter zFmt is a printf() style formatting string. This function
 ** formats it using the trailing arguments and returns the result as
@@ -3063,22 +3054,6 @@ static void fts5ApiCallback(
 }
 
 
-/*
-** Given cursor id iId, return a pointer to the corresponding Fts5Table 
-** object. Or NULL If the cursor id does not exist.
-*/
-Fts5Table *sqlite3Fts5TableFromCsrid(
-  Fts5Global *pGlobal,            /* FTS5 global context for db handle */
-  i64 iCsrId                      /* Id of cursor to find */
-){
-  Fts5Cursor *pCsr;
-  pCsr = fts5CursorFromCsrid(pGlobal, iCsrId);
-  if( pCsr ){
-    return (Fts5Table*)pCsr->base.pVtab;
-  }
-  return 0;
-}
-
 /*
 ** Return a "position-list blob" corresponding to the current position of
 ** cursor pCsr via sqlite3_result_blob(). A position-list blob contains
@@ -3170,7 +3145,13 @@ static int fts5ColumnMethod(
 
   if( pCsr->ePlan==FTS5_PLAN_SPECIAL ){
     if( iCol==pConfig->nCol ){
-      sqlite3_result_int64(pCtx, pCsr->iSpecial);
+      if( pCsr->iSpecial==-1 ){
+        /* Used by fts5vocab to find the Fts5Table object. A pointer is used
+        ** so that the value cannot be forged by some other type of table.  */
+        sqlite3_result_pointer(pCtx, (void*)&pTab->p, FTS5_TABLE_PTR, 0);
+      }else{
+        sqlite3_result_int64(pCtx, pCsr->iSpecial);
+      }
     }
   }else
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fts5SpecialMatch`
- 外部函数：`object`
- 外部函数：`printf`
- 外部函数：`query`
- 外部函数：`sqlite3Fts5IndexReads`
- 外部函数：`sqlite3_result_int64`
- 外部函数：`sqlite3_strnicmp`
- 外部函数：`xColumnSize`
- 大写宏：`FTS5`
- 大写宏：`FTS5_PLAN_MATCH`
- 大写宏：`FTS5_PLAN_XXX`
- 大写宏：`NULL`
- 大写宏：`SQLITE_NOMEM`
- 外部类型：`An`
- 外部类型：`Associated`
- 外部类型：`Assuming`
- 外部类型：`Base`
- 外部类型：`Cursor`
- 外部类型：`Default`
- 外部类型：`First`
- 外部类型：`Fts5Auxiliary`
- 外部类型：`Fts5Cursor`
- 外部类型：`Fts5Global`
- 外部类型：`Fts5Table`
- 外部类型：`Fts5TokenizerModule`
- 外部类型：`Given`
- 外部类型：`Id`
- 外部类型：`If`
- 外部类型：`Next`
- 外部类型：`Or`
- 外部类型：`Parameter`
- 外部类型：`Return`
- 外部类型：`SQLite`
- 外部类型：`These`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`User`
- 外部类型：`Values`
- 外部类型：`Zero`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-f63d7a56ee` → 本草稿移入 `cases/defect/auto-sqlite-f63d7a56ee/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
