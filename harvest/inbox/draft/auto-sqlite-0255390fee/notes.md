# auto-sqlite-0255390fee

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#bdef3073545dc46258a02853562b4c1750c476af](https://github.com/sqlite/sqlite/commit/bdef3073545dc46258a02853562b4c1750c476af) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 37 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bdef3073545dc46258a02853562b4c1750c476af (https://github.com/sqlite/sqlite/commit/bdef3073545dc46258a02853562b4c1750c476af)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 553；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bdef3073545dc46258a02853562b4c1750c476af Add the vtablog extension to fuzzcheck, with at most 25 rows per table. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -35,7 +35,9 @@
 **     SELECT * FROM t1;
 **
 ** The schema= argument defines the schema of the virtual table.  The
-** rows= argument defines the number of rows.  The command= argument is
+** rows= argument defines the number of rows.  The number of rows is
+** capped at VTABLOG_MAX_ROWS, which defaults to 100000 and can be changed
+** at compile-time using -DVTABLOG_MAX_ROWS=N.  The command= argument is
 ** SQL to which the logging information is sent.  The following parameters
 ** are available to the command:
 **
@@ -67,11 +69,13 @@
 **
 ********************************* COMPILING ***********************************
 **
-** Compile as a loadable extension using a command like one of the folowing:
+** Compile as a loadable extension using a command like one of the following:
 **
 **   (linux)    gcc -fPIC -shared vtablog.c -o vtablog.so
 **   (mac)      clang -fPIC -dynamiclib vtablog.c -o vtablog.dylib
 **   (windows)  cl vtablog.c -link -dll -out:vtablog.dll
+**
+** Add -DVTABLOG_MAX_ROWS=N to change the maximum number of rows.
 */
 #ifndef TH3_VERSION
   /* These bits for separate compilation as a loadable extension, only */
@@ -88,9 +92,11 @@
   #define ATOI(X)    (int)th3atoi64(X)
 #endif
 
-/* vtablog_vtab is a subclass of sqlite3_vtab which will
-** serve as the underlying representation of a vtablog virtual table
-*/
+/* The maximum number of rows in a vtablog table */
+#ifndef VTABLOG_MAX_ROWS
+# define VTABLOG_MAX_ROWS 100000
+#endif
+
 /* Index of each method in vtablog_vtab.azCmd[] and azVtablogMethod[] */
 #define VTABLOG_XCREATE        0
 #define VTABLOG_XCONNECT       1
@@ -129,6 +135,9 @@ static const char *const azVtablogMethod[VTABLOG_NMETHOD] = {
   "xRelease",    "xRollbackTo",  "xIntegrity"
 };
 
+/* vtablog_vtab is a subclass of sqlite3_vtab which will
+** serve as the underlying representation of a vtablog virtual table
+*/
 typedef struct vtablog_vtab vtablog_vtab;
 struct vtablog_vtab {
   sqlite3_vtab base;  /* Base class - must be first */
@@ -163,7 +172,7 @@ static const char *vtablog_skip_whitespace(const char *z){
 /* Remove trailing whitespace from the end of string z[] */
 static void vtablog_trim_whitespace(char *z){
   size_t n = strlen(z);
-  while( n>0 && ISSPACE(z[n]) ) n--;
+  while( n>0 && ISSPACE(z[n-1]) ) n--;
   z[n] = 0;
 }
 
@@ -294,7 +303,6 @@ static const char *vtablogCmd(vtablog_vtab *pTab, int iMethod){
 ** Run the command for method iMethod of virtual table pTab.  Return
 ** an error code if the command fails and relay_errors=1 is set, leaving
 ** the error message in pTab->base.zErrMsg.  Otherwise return SQLITE_OK.
-** Errors in the default command are never relayed.
 */
 static int vtablogLog(
   vtablog_vtab *pTab,
@@ -391,11 +399,15 @@ static int vtablogConnectCreate(
   if( rc==SQLITE_OK ){
     pNew = sqlite3_malloc( sizeof(*pNew) );
     *ppVtab = (sqlite3_vtab*)pNew;
-    if( pNew==0 ) return SQLITE_NOMEM;
+    if( pNew==0 ){
+      rc = SQLITE_NOMEM;
+      goto vtablog_end_connect;
+    }
     memset(pNew, 0, sizeof(*pNew));
     pNew->db = db;
     pNew->nRow = 10;
     if( zNRow ) pNew->nRow = ATOI(zNRow);
+    if( pNew->nRow>VTABLOG_MAX_ROWS ) pNew->nRow = VTABLOG_MAX_ROWS;
     sqlite3_str_appendf(pOut,",nrow:%d", pNew->nRow);
     pNew->zDb = sqlite3_mprintf("%s", argv[1]);
     pNew->zName = sqlite3_mprintf("%s", argv[2]);
@@ -550,10 +562,10 @@ static int vtablogColumn(
   char zVal[50];
 
   if( i<26 ){
-    sqlite3_snprintf(sizeof(zVal),zVal,"%c%d", 
-                     "abcdefghijklmnopqrstuvwyz"[i], pCur->iRowid);
+    sqlite3_snprintf(sizeof(zVal),zVal,"%c%lld", 
+                     "abcdefghijklmnopqrstuvwxyz"[i], pCur->iRowid);
   }else{
-    sqlite3_snprintf(sizeof(zVal),zVal,"{%d}%d", i, pCur->iRowid);
+    sqlite3_snprintf(sizeof(zVal),zVal,"{%d}%lld", i, pCur->iRowid);
   }
   sqlite3_str_appendf(pOut,"{cursor:%d, i:%d, val:\"%s\"}",
                       pCur->iCursor, i, zVal);
@@ -625,6 +637,7 @@ static void vtablogQuote(sqlite3_str *pOut
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`isspace`
- 外部函数：`memset`
- 外部函数：`sqlite3_bind_parameter_index`
- 外部函数：`sqlite3_bind_text`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_snprintf`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_str_appendchar`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_finish`
- 外部函数：`sqlite3_str_new`
- 外部函数：`sqlite3_value_text`
- 外部函数：`strlen`
- 外部函数：`th3atoi64`
- 外部函数：`void`
- 大写宏：`COMPILING`
- 大写宏：`FROM`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`TH3_VERSION`
- 外部类型：`Base`
- 外部类型：`Compile`
- 外部类型：`Errors`
- 外部类型：`Index`
- 外部类型：`Otherwise`
- 外部类型：`Remove`
- 外部类型：`Return`
- 外部类型：`Run`
- 外部类型：`The`
- 外部类型：`These`
- 外部类型：`Write`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0255390fee` → 本草稿移入 `cases/defect/auto-sqlite-0255390fee/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
