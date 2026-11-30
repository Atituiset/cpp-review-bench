# auto-sqlite-4eaa9f0614

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#18d88a276c203d0f28f8bcbeeb53b1ee73616b5e](https://github.com/sqlite/sqlite/commit/18d88a276c203d0f28f8bcbeeb53b1ee73616b5e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 210 |
| 编译错误数（gcc syntax-only） | 46（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #18d88a276c203d0f28f8bcbeeb53b1ee73616b5e (https://github.com/sqlite/sqlite/commit/18d88a276c203d0f28f8bcbeeb53b1ee73616b5e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 927；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 18d88a276c203d0f28f8bcbeeb53b1ee73616b5e Enhance sqlite3_recover_step(), _run(), and _finish() return SQLITE_MISUSE,  :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -243,6 +243,7 @@ struct sqlite3_recover {
 
   int eState;
   int bCloseTransaction;
+  int bInSql;                     /* True while the xSql callback is running */
 
   /* Variables used with eState==RECOVER_STATE_WRITING */
   RecoverStateW1 w1;
@@ -924,7 +925,10 @@ static int recoverCacheSchema(sqlite3_recover *p){
 */
 static void recoverSqlCallback(sqlite3_recover *p, const char *zSql){
   if( p->errCode==SQLITE_OK && p->xSql ){
-    int res = p->xSql(p->pSqlCtx, zSql);
+    int res;
+    p->bInSql = 1;
+    res = p->xSql(p->pSqlCtx, zSql);
+    p->bInSql = 0;
     if( res ){
       recoverError(p, SQLITE_ERROR, "callback returned an error - %d", res);
     }
@@ -2952,6 +2956,7 @@ int sqlite3_recover_config(sqlite3_recover *p, int op, void *pArg){
 */
 int sqlite3_recover_step(sqlite3_recover *p){
   if( p==0 ) return SQLITE_NOMEM;
+  if( p->bInSql ) return SQLITE_MISUSE;
   if( p->errCode==SQLITE_OK ) recoverStep(p);
   if( p->eState==RECOVER_STATE_DONE && p->errCode==SQLITE_OK ){
     return SQLITE_DONE;
@@ -2964,6 +2969,7 @@ int sqlite3_recover_step(sqlite3_recover *p){
 ** else an SQLite error code.
 */
 int sqlite3_recover_run(sqlite3_recover *p){
+  if( p && p->bInSql ) return SQLITE_MISUSE;
   while( SQLITE_OK==sqlite3_recover_step(p) );
   return sqlite3_recover_errcode(p);
 }
@@ -2977,11 +2983,16 @@ int sqlite3_recover_run(sqlite3_recover *p){
 ** A copy of the value returned by the first call made to sqlite3_recover_run()
 ** on this handle is returned, or SQLITE_OK if sqlite3_recover_run() has
 ** not been called on this handle.
+**
+** If this function is called from within the xSql callback, it does nothing
+** and returns SQLITE_MISUSE.
 */
 int sqlite3_recover_finish(sqlite3_recover *p){
   int rc;
   if( p==0 ){
     rc = SQLITE_NOMEM;
+  }else if( p->bInSql ){
+    rc = SQLITE_MISUSE;
   }else{
     recoverFinalCleanup(p);
     if( p->bCloseTransaction && sqlite3_get_autocommit(p->dbIn)==0 ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`char`
- 外部函数：`columns`
- 外部函数：`db`
- 外部函数：`dbschema`
- 外部函数：`field`
- 外部函数：`freelist`
- 外部函数：`getpage`
- 外部函数：`index_xinfo`
- 外部函数：`int`
- 外部函数：`map`
- 外部函数：`max`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`of`
- 外部函数：`p`
- 外部函数：`pages`
- 外部函数：`pragma_index_list`
- 外部函数：`quote`
- 外部函数：`read_i32`
- 外部函数：`recoverAssertMutexHeld`
- 外部函数：`recoverLeaveMutex`
- 外部函数：`recoverStrlen`
- 外部函数：`replace`
- 外部函数：`roots`
- 外部函数：`s`
- 外部函数：`schema`
- 外部函数：`seq`
- 外部函数：`sescape_crlf`
- 外部函数：`sqlite3_backup_finish`
- 外部函数：`sqlite3_backup_init`
- 外部函数：`sqlite3_backup_step`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_text`
- 外部函数：`sqlite3_bind_value`
- 外部函数：`sqlite3_clear_bindings`
- 外部函数：`sqlite3_close`
- 外部函数：`sqlite3_column_blob`
- 外部函数：`sqlite3_column_bytes`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_column_value`
- 外部函数：`sqlite3_create_function`
- 外部函数：`sqlite3_db_handle`
- 外部函数：`sqlite3_dbdata_init`
- 外部函数：`sqlite3_errcode`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_file_control`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_get_autocommit`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_open`
- 外部函数：`sqlite3_open_v2`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_recover_config`
- 外部函数：`sqlite3_recover_errmsg`
- 外部函数：`sqlite3_recover_finish`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_result_blob`
- 外部函数：`sqlite3_result_error`
- 外部函数：`sqlite3_result_error_code`
- 外部函数：`sqlite3_result_error_nomem`
- 外部函数：`sqlite3_result_int`
- 外部函数：`sqlite3_result_int64`
- 外部函数：`sqlite3_result_text`
- 外部函数：`sqlite3_result_value`
- 外部函数：`sqlite3_snprintf`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_stricmp`
- 外部函数：`sqlite3_user_data`
- 外部函数：`sqlite3_value_blob`
- 外部函数：`sqlite3_value_bytes`
- 外部函数：`sqlite3_value_dup`
- 外部函数：`sqlite3_value_free`
- 外部函数：`sqlite3_value_int`
- 外部函数：`sqlite3_value_int64`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`sqlite_dbdata`
- 外部函数：`sqlite_dbpage`
- 外部函数：`sqlite_dbptr`
- 外部函数：`squote`
- 外部函数：`strlen`
- 外部函数：`strstr`
- 外部函数：`t1`
- 外部函数：`table`
- 外部函数：`table_xinfo`
- 外部函数：`tables`
- 外部函数：`trunk`
- 外部函数：`trunkdata`
- 外部函数：`use`
- 外部函数：`used`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`void`
- 外部函数：`xSql`
- 外部函数：`zquote`
- 大写宏：`ALL`
- 大写宏：`AND`
- 大写宏：`API`
- 大写宏：`ASC`
- 大写宏：`ATTACH`
- 大写宏：`AUTOINCREMENT`
- 大写宏：`BEGIN`
- 大写宏：`CASE`
- 大写宏：`COMMIT`
- 大写宏：`CREATE`
- 大写宏：`DELETE`
- 大写宏：`DESC`
- 大写宏：`DROP`
- 大写宏：`ELSE`
- 大写宏：`END`
- 大写宏：`FROM`
- 大写宏：`GLOB`
- 大写宏：`GROUP`
- 大写宏：`IGNORE`
- 大写宏：`INPUT`
- 大写宏：`INSERT`
- 大写宏：`INT`
- 大写宏：`INTEGER`
- 大写宏：`INTO`
- 大写宏：`IPK`
- 大写宏：`KEY`
- 大写宏：`LIKE`
- 大写宏：`LIMIT`
- 大写宏：`NDEBUG`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`PRAGMA`
- 大写宏：`PRIMARY`
- 大写宏：`RECOVER_STATE_LOSTANDFOUND`
- 大写宏：`RECURSIVE`
- 大写宏：`ROLLBACK`
- 大写宏：`ROWID`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_CONSTRAINT`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_FCNTL_FILE_POINTER`
- 大写宏：`SQLITE_FCNTL_RESET_CACHE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NOTADB`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_OPEN_CREATE`
- 大写宏：`SQLITE_OPEN_READWRITE`
- 大写宏：`SQLITE_OPEN_URI`
- 大写宏：`SQLITE_RECOVER_FREELIST_CORRUPT`
- 大写宏：`SQLITE_RECOVER_ROWIDS`
- 大写宏：`SQLITE_RECOVER_SLOWINDEXES`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`SQLITE_UTF8`
- 大写宏：`TABLE`
- 大写宏：`THEN`
- 大写宏：`UNION`
- 大写宏：`URI`
- 大写宏：`VALUES`
- 大写宏：`VIRTUAL`
- 大写宏：`WHEN`
- 大写宏：`WHERE`
- 大写宏：`WITH`
- 大写宏：`WITHOUT`
- 外部类型：`Allocate`
- 外部类型：`And`
- 外部类型：`Attempt`
- 外部类型：`Bind`
- 外部类型：`Copies`
- 外部类型：`Discard`
- 外部类型：`Error`
- 外部类型：`Fields`
- 外部类型：`Figure`
- 外部类型：`Find`
- 外部类型：`For`
- 外部类型：`Func`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Include`
- 外部类型：`Input`
- 外部类型：`Insert`
- 外部类型：`List`
- 外部类型：`Name`
- 外部类型：`New`
- 外部类型：`Note`
- 外部类型：`Number`
- 外部类型：`Omit`
- 外部类型：`Open`
- 外部类型：`Output`
- 外部类型：`Pointer`
- 外部类型：`Prepare`
- 外部类型：`Recover`
- 外部类型：`RecoverBitmap`
- 外部类型：`RecoverColumn`
- 外部类型：`RecoverStateLAF`
- 外部类型：`RecoverStateW1`
- 外部类型：`RecoverTable`
- 外部类型：`Regardless`
- 外部类型：`Register`
- 外部类型：`Result`
- 外部类型：`Root`
- 外部类型：`SQLite`
- 外部类型：`Space`
- 外部类型：`State`
- 外部类型：`Stored`
- 外部类型：`Such`
- 外部类型：`The`
- 外部类型：`These`
- 外部类型：`This`
- 外部类型：`Truncate`
- 外部类型：`Try`
- 外部类型：`Two`
- 外部类型：`Values`
- 外部类型：`Variables`
- 外部类型：`Virtual`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-4eaa9f0614` → 本草稿移入 `cases/defect/auto-sqlite-4eaa9f0614/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
