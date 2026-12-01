# auto-sqlite-9b26b1d3e5

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#d7f050e758923ffe51db393ffb8bbfcd61d446c8](https://github.com/sqlite/sqlite/commit/d7f050e758923ffe51db393ffb8bbfcd61d446c8) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 105（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d7f050e758923ffe51db393ffb8bbfcd61d446c8 (https://github.com/sqlite/sqlite/commit/d7f050e758923ffe51db393ffb8bbfcd61d446c8)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 175；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d7f050e758923ffe51db393ffb8bbfcd61d446c8 Add the relay_errors=1 option to the vtablog.c extension. :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -48,6 +48,13 @@
 **     $api                Name of the virtual table method that provoked
 **                         the command.
 **
+** Errors in the command are normally ignored.  If the relay_errors=1
+** argument is given together with command=, then an error in the command
+** becomes an error of the virtual table method that ran it, and so is
+** relayed to the statement that invoked that method.  Errors in the
+** command run by xDisconnect, xEof, and xFindFunction are still ignored,
+** since those methods have no way to report an error.
+**
 ** Any other table whose name starts with the name of this virtual table
 ** followed by "_" and contains the text "shadow" is considered a shadow
 ** table.
@@ -87,6 +94,7 @@ struct vtablog_vtab {
   char *zCommand;     /* SQL used to log API operations */
   int nRow;           /* Number of rows in the table */
   int nCursor;        /* Number of cursors created */
+  int bRelayErr;      /* Relay errors in zCommand to the caller */
 };
 
 /* vtablog_cursor is a subclass of sqlite3_vtab_cursor which will
@@ -171,13 +179,17 @@ static int vtablog_string_parameter(
 
 /*
 ** Record a virtual table operation log entry.
+**
+** If pzErr is not NULL and the command fails, write the error message
+** into *pzErr and return the error code.  Otherwise return SQLITE_OK.
 */
-static void vtablogDoLog(
+static int vtablogDoLog(
   sqlite3 *db,
   const char *zCmd,
   const char *zTabName,
   const char *zApiName,
-  sqlite3_str *pOut
+  sqlite3_str *pOut,
+  char **pzErr            /* Write errors here.  NULL to ignore errors */
 ){
   sqlite3_stmt *pStmt = 0;
   int rc;
@@ -209,9 +221,29 @@ static void vtablogDoLog(
     }
   }
   while( SQLITE_ROW==sqlite3_step(pStmt) ){}
+  rc = sqlite3_reset(pStmt);
 done_log:
+  if( rc!=SQLITE_OK && pzErr ){
+    sqlite3_free(*pzErr);
+    *pzErr = sqlite3_mprintf("%s", sqlite3_errmsg(db));
+  }
   sqlite3_finalize(pStmt);
   sqlite3_free(zContent);
+  return pzErr ? rc : SQLITE_OK;
+}
+
+/*
+** Run the command for method zApiName of virtual table pTab.  Return
+** an error code if the command fails and relay_errors=1 is set, leaving
+** the error message in pTab->base.zErrMsg.  Otherwise return SQLITE_OK.
+*/
+static int vtablogLog(
+  vtablog_vtab *pTab,
+  const char *zApiName,
+  sqlite3_str *pOut
+){
+  return vtablogDoLog(pTab->db, pTab->zCommand, pTab->zName, zApiName, pOut,
+                      pTab->bRelayErr ? &pTab->base.zErrMsg : 0);
 }
 
 /*
@@ -235,12 +267,14 @@ static int vtablogConnectCreate(
   char **pzErr,
   int isCreate
 ){
-  vtablog_vtab *pNew;
+  vtablog_vtab *pNew = 0;
   int i;
   int rc;
+  int bRelayErr = 0;
   char *zSchema = 0;
   char *zNRow = 0;
   char *zCommand = 0;
+  char *zRelay = 0;
   const char *zApi = isCreate ? "xCreate" : "xConnect";
   sqlite3_str *pOut = sqlite3_str_new(db);
 
@@ -268,7 +302,12 @@ static int vtablogConnectCreate(
       rc = SQLITE_ERROR;
       goto vtablog_end_connect;
     }
+    if( vtablog_string_parameter(pzErr, "relay_errors", z, &zRelay) ){
+      rc = SQLITE_ERROR;
+      goto vtablog_end_connect;
+    }
   }
+  if( zRelay && zCommand ) bRelayErr = ATOI(zRelay)!=0;
   if( zSchema==0 ){
     zSchema = sqlite3_mprintf("%s","CREATE TABLE x(a,b);");
   }
@@ -288,15 +327,30 @@ static int vtablogConnectCreate(
     if( zCommand ){
       pNew->zCommand = sqlite3_mprintf("%s", zCommand);
     }
+    pNew->bRelayErr = bRelayErr;
     sqlite3_str_appendf(pOut, ",command:%Q", zCommand);
+    sqlite3_str_appendf(pOut, ",relay_errors:%d", bRelayErr);
   }
 
 vtablog_end_connect:
   sqlite3_str_appendchar(pOut, 1, '}');
-  vtablogDoLog(db, zCommand, argv[2], zApi, pOut);
+  if( rc==SQLITE_OK && bRelayErr ){
+    rc = vtablogDoLog(db, zCommand, argv[2], zApi, pOut, pzErr);
+    if( rc!=SQLITE_OK ){
+      /* SQLite does not call xDisconnect after a failed constructor */
+      sqlite3_free(pNew->zDb);
+      sqlite3_free(pNew->zName);
+      sqlite3_free(pNew->zCommand);
+      sqlite3_fre
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memset`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_result_text`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_str_appendchar`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_new`
- 外部函数：`vtablogDisconnect`
- 外部函数：`x`
- 大写宏：`API`
- 大写宏：`CREATE`
- 大写宏：`SQL`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`TABLE`
- 外部类型：`Any`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Record`
- 外部类型：`vtablog_cursor`
- 外部类型：`vtablog_vtab`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-9b26b1d3e5` → 本草稿移入 `cases/defect/auto-sqlite-9b26b1d3e5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
