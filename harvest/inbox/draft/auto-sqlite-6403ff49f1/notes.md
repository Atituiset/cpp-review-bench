# auto-sqlite-6403ff49f1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#26563c31ce0a79b6253e69545793c23c9d4be4ae](https://github.com/sqlite/sqlite/commit/26563c31ce0a79b6253e69545793c23c9d4be4ae) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 62（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #26563c31ce0a79b6253e69545793c23c9d4be4ae (https://github.com/sqlite/sqlite/commit/26563c31ce0a79b6253e69545793c23c9d4be4ae)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 341；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 26563c31ce0a79b6253e69545793c23c9d4be4ae Enhance the ext/misc/vtablog.c extension (used for testing and debugging only) :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -48,12 +48,18 @@
 **     $api                Name of the virtual table method that provoked
 **                         the command.
 **
+** A command can also be given for a single method using an argument
+** whose name is the name of that method, in any case.  For example,
+** xDestroy='SELECT 1' or XUPDATE='SELECT 2'.  A method that has its own
+** command runs that command in place of the command= command.  Every
+** method of sqlite3_module except xShadowName can have its own command.
+**
 ** Errors in the command are normally ignored.  If the relay_errors=1
-** argument is given together with command=, then an error in the command
-** becomes an error of the virtual table method that ran it, and so is
-** relayed to the statement that invoked that method.  Errors in the
-** command run by xDisconnect, xEof, and xFindFunction are still ignored,
-** since those methods have no way to report an error.
+** argument is given, then an error in a command given by command= or
+** by a method argument becomes an error of the virtual table method that
+** ran it, and so is relayed to the statement that invoked that method.
+** Errors in the command run by xDisconnect, xEof, and xFindFunction are
+** still ignored, since those methods have no way to report an error.
 **
 ** Any other table whose name starts with the name of this virtual table
 ** followed by "_" and contains the text "shadow" is considered a shadow
@@ -85,16 +91,55 @@
 /* vtablog_vtab is a subclass of sqlite3_vtab which will
 ** serve as the underlying representation of a vtablog virtual table
 */
+/* Index of each method in vtablog_vtab.azCmd[] and azVtablogMethod[] */
+#define VTABLOG_XCREATE        0
+#define VTABLOG_XCONNECT       1
+#define VTABLOG_XBESTINDEX     2
+#define VTABLOG_XDISCONNECT    3
+#define VTABLOG_XDESTROY       4
+#define VTABLOG_XOPEN          5
+#define VTABLOG_XCLOSE         6
+#define VTABLOG_XFILTER        7
+#define VTABLOG_XNEXT          8
+#define VTABLOG_XEOF           9
+#define VTABLOG_XCOLUMN       10
+#define VTABLOG_XROWID        11
+#define VTABLOG_XUPDATE       12
+#define VTABLOG_XBEGIN        13
+#define VTABLOG_XSYNC         14
+#define VTABLOG_XCOMMIT       15
+#define VTABLOG_XROLLBACK     16
+#define VTABLOG_XFINDFUNCTION 17
+#define VTABLOG_XRENAME       18
+#define VTABLOG_XSAVEPOINT    19
+#define VTABLOG_XRELEASE      20
+#define VTABLOG_XROLLBACKTO   21
+#define VTABLOG_XINTEGRITY    22
+#define VTABLOG_NMETHOD       23
+
+/* Names of the methods.  These are also the names of the arguments
+** that set a command for a single method.
+*/
+static const char *const azVtablogMethod[VTABLOG_NMETHOD] = {
+  "xCreate",     "xConnect",     "xBestIndex",   "xDisconnect",
+  "xDestroy",    "xOpen",        "xClose",       "xFilter",
+  "xNext",       "xEof",         "xColumn",      "xRowid",
+  "xUpdate",     "xBegin",       "xSync",        "xCommit",
+  "xRollback",   "xFindFunction","xRename",      "xSavepoint",
+  "xRelease",    "xRollbackTo",  "xIntegrity"
+};
+
 typedef struct vtablog_vtab vtablog_vtab;
 struct vtablog_vtab {
   sqlite3_vtab base;  /* Base class - must be first */
   sqlite3 *db;        /* The database connection */
   char *zDb;          /* Schema name.  argv[1] of xConnect/xCreate */
   char *zName;        /* Table name.  argv[2] of xConnect/xCreate */
   char *zCommand;     /* SQL used to log API operations */
+  char *azCmd[VTABLOG_NMETHOD];  /* SQL for each method, or NULL */
   int nRow;           /* Number of rows in the table */
   int nCursor;        /* Number of cursors created */
-  int bRelayErr;      /* Relay errors in zCommand to the caller */
+  int bRelayErr;      /* Relay errors in commands to the caller */
 };
 
 /* vtablog_cursor is a subclass of sqlite3_vtab_cursor which will
@@ -139,20 +184,22 @@ static void vtablog_dequote(char *z){
 }
 
 /* Check to see if the string is of the form:  "TAG = VALUE" with optional
-** whitespace before and around tokens.  If it is, return a pointe
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atoi`
- 外部函数：`format`
- 外部函数：`isspace`
- 外部函数：`s`
- 外部函数：`sqlite3_bind_parameter_index`
- 外部函数：`sqlite3_bind_text`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_result_text`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_str_appendchar`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_finish`
- 外部函数：`sqlite3_str_new`
- 外部函数：`strlen`
- 外部函数：`strncmp`
- 外部函数：`th3puts`
- 外部函数：`void`
- 外部函数：`vtablogDisconnect`
- 外部函数：`x`
- 大写宏：`API`
- 大写宏：`CREATE`
- 大写宏：`DROP`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`TABLE`
- 大写宏：`TAG`
- 大写宏：`VALUE`
- 外部类型：`Any`
- 外部类型：`Base`
- 外部类型：`Check`
- 外部类型：`Decode`
- 外部类型：`Errors`
- 外部类型：`If`
- 外部类型：`Leave`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Otherwise`
- 外部类型：`Parameter`
- 外部类型：`Raw`
- 外部类型：`Relay`
- 外部类型：`Return`
- 外部类型：`Run`
- 外部类型：`SQLite`
- 外部类型：`Schema`
- 外部类型：`Table`
- 外部类型：`The`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-6403ff49f1` → 本草稿移入 `cases/defect/auto-sqlite-6403ff49f1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
