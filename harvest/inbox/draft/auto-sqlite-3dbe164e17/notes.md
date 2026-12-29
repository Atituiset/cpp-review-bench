# auto-sqlite-3dbe164e17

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
| 外部依赖数（dep_count） | 41 |
| 编译错误数（gcc syntax-only） | 16（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #932afe8238c0ff7c665c6ec16d75119a6b361a18 (https://github.com/sqlite/sqlite/commit/932afe8238c0ff7c665c6ec16d75119a6b361a18)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 51；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 932afe8238c0ff7c665c6ec16d75119a6b361a18 Use sqlite3_result_pointer()/value_pointer() to pass the fts5 table pointer to the fts5vocab module. Report [bugs:/info/ :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -48,7 +48,6 @@ struct Fts5VocabTable {
   char *zFts5Tbl;                 /* Name of fts5 table */
   char *zFts5Db;                  /* Db containing fts5 table */
   sqlite3 *db;                    /* Database handle */
-  Fts5Global *pGlobal;            /* FTS5 global object for this database */
   int eType;                      /* FTS5_VOCAB_COL, ROW or INSTANCE */
   unsigned bBusy;                 /* True if busy */
   int bUtf8;                      /* True if the database encoding is UTF-8 */
@@ -194,7 +193,7 @@ static int fts5VocabDestroyMethod(sqlite3_vtab *pVtab){
 */
 static int fts5VocabInitVtab(
   sqlite3 *db,                    /* The SQLite database connection */
-  void *pAux,                     /* Pointer to Fts5Global object */
+  void *pAux,                     /* Pointer to Fts5Global object (unused) */
   int argc,                       /* Number of elements in argv array */
   const char * const *argv,       /* xCreate/xConnect argument array */
   sqlite3_vtab **ppVTab,          /* Write the resulting vtab structure here */
@@ -210,6 +209,7 @@ static int fts5VocabInitVtab(
   int rc = SQLITE_OK;             /* Return code */
   int bDb;
 
+  UNUSED_PARAM(pAux);
   bDb = (argc==6 && strlen(argv[1])==4 && memcmp("temp", argv[1], 4)==0);
 
   if( argc!=5 && bDb==0 ){
@@ -233,7 +233,6 @@ static int fts5VocabInitVtab(
     nByte = sizeof(Fts5VocabTable) + nDb + nTab;
     pRet = sqlite3Fts5MallocZero(&rc, nByte);
     if( pRet ){
-      pRet->pGlobal = (Fts5Global*)pAux;
       pRet->eType = eType;
       pRet->db = db;
       pRet->bUtf8 = fts5VocabIsUtf8(db);
@@ -408,8 +407,12 @@ static int fts5VocabOpenMethod(
 
   pTab->bBusy = 1;
   if( pStmt && sqlite3_step(pStmt)==SQLITE_ROW ){
-    i64 iId = sqlite3_column_int64(pStmt, 0);
-    pFts5 = sqlite3Fts5TableFromCsrid(pTab->pGlobal, iId);
+    /* If zFts5Tbl is not really an fts5 table, then the value returned by the
+    ** query is not an FTS5_TABLE_PTR pointer and pFts5 is set to NULL. If it 
+    ** is, then pStmt holds a reference to the fts5 table.  */
+    pFts5 = (Fts5Table*)sqlite3_value_pointer(
+        sqlite3_column_value(pStmt, 0), FTS5_TABLE_PTR
+    );
   }
   pTab->bBusy = 0;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`sqlite3Fts5Dequote`
- 外部函数：`sqlite3Fts5MallocZero`
- 外部函数：`sqlite3Fts5Strndup`
- 外部函数：`sqlite3Fts5TableFromCsrid`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_declare_vtab`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_stricmp`
- 外部函数：`strlen`
- 外部函数：`vocab`
- 大写宏：`CREATE`
- 大写宏：`FTS5`
- 大写宏：`INSTANCE`
- 大写宏：`KEY`
- 大写宏：`PRAGMA`
- 大写宏：`PRIMARY`
- 大写宏：`ROW`
- 大写宏：`ROWID`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`UTF`
- 大写宏：`WITHOUT`
- 外部类型：`Bytes`
- 外部类型：`Database`
- 外部类型：`Db`
- 外部类型：`Fts5Global`
- 外部类型：`Fts5VocabTable`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Pointer`
- 外部类型：`Return`
- 外部类型：`SQLite`
- 外部类型：`TABlE`
- 外部类型：`The`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3dbe164e17` → 本草稿移入 `cases/defect/auto-sqlite-3dbe164e17/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
