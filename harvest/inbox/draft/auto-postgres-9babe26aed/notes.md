# auto-postgres-9babe26aed

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#929b6673b8d3c34da8935881a67776b5bad7a634](https://github.com/postgres/postgres/commit/929b6673b8d3c34da8935881a67776b5bad7a634) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 267 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #929b6673b8d3c34da8935881a67776b5bad7a634 (https://github.com/postgres/postgres/commit/929b6673b8d3c34da8935881a67776b5bad7a634)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 9（原始 PR diff 行 1144；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 929b6673b8d3c34da8935881a67776b5bad7a634 Improvements to psql --single-step mode :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -27,10 +27,12 @@
 #include "fe_utils/cancel.h"
 #include "fe_utils/mbprint.h"
 #include "fe_utils/string_utils.h"
+#include "input.h"
 #include "mainloop.h"
 #include "mb/pg_wchar.h"
 #include "portability/instr_time.h"
 #include "settings.h"
+#include "tab-complete.h"
 
 static bool DescribeQuery(const char *query, double *elapsed_msec);
 static int	ExecQueryAndProcessResults(const char *query,
@@ -1106,6 +1108,107 @@ PrintQueryResult(PGresult *result, bool last,
 	return success;
 }
 
+/*
+ * Ask the user if the query should be executed, for --single-step mode.
+ *
+ * Returns true if it should be executed, false otherwise.
+ */
+static bool
+singlestep_verify(const char *query)
+{
+	const char *header;
+	const char *instructions;
+	char	   *prompt;
+	char	   *line = NULL;
+	bool		result;
+
+	/*
+	 * --single-step mode only makes sense when there's a human at the
+	 * terminal approving the queries.  Perhaps it could also be used by a
+	 * program connected to psql's stdin and stdout, while reading the SQL
+	 * from a file, but it seems far-fetched.  The point of --single-step mode
+	 * is to be extra careful before executing commands, so let's play it safe
+	 * and refuse to execute anything if the input is not an interactive
+	 * terminal, to prevent accidentally running commands that the user didn't
+	 * really mean to.
+	 */
+	if (pset.notty)
+	{
+		pg_log_error("single-step mode is active but not a tty, skipping command: %s", query);
+		return false;
+	}
+
+	/*
+	 * Construct the prompt.  On first call, print the query we're about to
+	 * execute and instructions.  If the user types something invalid, we'll
+	 * ask again, saying what was wrong with the response.
+	 */
+	header = _("/**(Single step mode: verify command)******************************************/");
+	instructions = _("/**(press return to proceed or enter x and return to cancel)*******************/\n");
+	prompt = psprintf("%s\n%s\n%s", header, query, instructions);
+
+	for (;;)
+	{
+		PromptInterruptContext prompt_ctx;	/* to let SIGINT cancel reading */
+
+		/* Check for cancellation before prompting */
+		if (CancelRequested)
+		{
+			result = false;
+			break;
+		}
+
+		/* Set up to let SIGINT cancel waiting for input */
+		prompt_ctx.jmpbuf = sigint_interrupt_jmp;
+		prompt_ctx.enabled = &sigint_interrupt_enabled;
+		prompt_ctx.canceled = false;
+
+		pg_free(line);
+		line = gets_interactive(prompt, NULL, COMPLETE_DISABLE, &prompt_ctx);
+
+		/*
+		 * If the prompt was canceled with Ctrl-C (SIGINT), bail out.
+		 * gets_interactive also returns NULL if the user hits Ctrl-D.  Treat
+		 * it the same as Ctrl-C.  (NULL means "end-of-file", but in
+		 * interactive mode we're not really reading from a file.)
+		 */
+		if (line == NULL || CancelRequested)
+		{
+			/* Cancel the script, but allow subsequent input from stdin. */
+			clearerr(stdin);
+			CancelRequested = true;
+			result = false;
+			break;
+		}
+
+		/* Return on an empty line executes the query */
+		if (strcmp(line, "") == 0)
+		{
+			result = true;
+			break;
+		}
+
+		/* 'x' + return skips the query */
+		if (strcmp(line, "x") == 0)
+		{
+			result = false;
+			pg_log_info("skipping");
+			break;
+		}
+
+		/*
+		 * Any other response is invalid.  Ask again, repeating the response
+		 * so that it's clear why we're asking again.
+		 */
+		pg_free(prompt);
+		prompt = psprintf(_("invalid response \"%s\"\n%s"),
+						  line, instructions);
+	}
+	pg_free(line);
+	pg_free(prompt);
+	return result;
+}
+
 /*
  * SendQuery: send the query string to the backend
  * (and print out result)
@@ -1141,18 +1244,7 @@ SendQuery(const char *query, int num_copy_from_stdin)
 
 	if (pset.singlestep)
 	{
-		char		buf[3];
-
-		fflush(stderr);
-		printf(_("/**(Single step mode: verify command)******************************************/\n"
-				 "%s\n"
-				 "/**(press return to proceed or enter x and return to cancel)*******************/\n"),
-			   query);
-		fflush(stdout);
-		if (fgets(buf, sizeof(buf), 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_`
- 外部函数：`appendPQExpBuffer`
- 外部函数：`appendPQExpBufferChar`
- 外部函数：`appendPQExpBufferStr`
- 外部函数：`connection_warnings`
- 外部函数：`createPQExpBuffer`
- 外部函数：`destroyPQExpBuffer`
- 外部函数：`disable_sigpipe_trap`
- 外部函数：`do_connect`
- 外部函数：`errors`
- 外部函数：`exit`
- 外部函数：`fclose`
- 外部函数：`ferror`
- 外部函数：`fflush`
- 外部函数：`fgets`
- 外部函数：`floor`
- 外部函数：`fopen`
- 外部函数：`format_type`
- 外部函数：`fprintf`
- 外部函数：`fputs`
- 外部函数：`free`
- 外部函数：`gettext_noop`
- 外部函数：`handleCopyIn`
- 外部函数：`handleCopyOut`
- 外部函数：`html_escaped_print`
- 外部函数：`initPQExpBuffer`
- 外部函数：`isalpha`
- 外部函数：`length`
- 外部函数：`lengthof`
- 外部函数：`ms`
- 外部函数：`pclose`
- 外部函数：`pfree`
- 外部函数：`pg_encoding_to_char`
- 外部函数：`pg_free`
- 外部函数：`pg_log_error`
- 外部函数：`pg_log_info`
- 外部函数：`pg_log_warning`
- 外部函数：`pg_strncasecmp`
- 外部函数：`popen`
- 外部函数：`printQuery`
- 外部函数：`printf`
- 外部函数：`printfPQExpBuffer`
- 外部函数：`psprintf`
- 外部函数：`psql_scan`
- 外部函数：`psql_scan_count_copy_from_stdin`
- 外部函数：`psql_scan_create`
- 外部函数：`psql_scan_destroy`
- 外部函数：`psql_scan_setup`
- 外部函数：`puts`
- 外部函数：`restorePsetInfo`
- 外部函数：`restore_sigpipe_trap`
- 外部函数：`s`
- 外部函数：`skip_white_space`
- 外部函数：`snprintf`
- 外部函数：`status`
- 外部函数：`strcmp`
- 外部函数：`strlen`
- 外部函数：`strncmp`
- 外部函数：`termPQExpBuffer`
- 外部函数：`traditional`
- 外部函数：`wait_result_to_exit_code`
- 大写宏：`ALL`
- 大写宏：`ALTER`
- 大写宏：`AND`
- 大写宏：`BEGIN`
- 大写宏：`CHAIN`
- 大写宏：`CLIENT_ENCODING`
- 大写宏：`CLUSTER`
- 大写宏：`COMMIT`
- 大写宏：`CONCURRENTLY`
- 大写宏：`CONNECTION_BAD`
- 大写宏：`COPY`
- 大写宏：`COPY_IN`
- 大写宏：`CREATE`
- 大写宏：`DELETE`
- 大写宏：`DISCARD`
- 大写宏：`DROP`
- 大写宏：`ECHO_ALL`
- 大写宏：`ENCODING`
- 大写宏：`ENOMEM`
- 大写宏：`ERROR`
- 大写宏：`EXIT_BADCONN`
- 大写宏：`FATAL`
- 大写宏：`FETCH_COUNT`
- 大写宏：`FILE`
- 大写宏：`FROM`
- 大写宏：`INDEX`
- 大写宏：`INSERT`
- 大写宏：`INSTR_TIME_GET_MILLISEC`
- 大写宏：`INSTR_TIME_SET_CURRENT`
- 大写宏：`INSTR_TIME_SET_ZERO`
- 大写宏：`INSTR_TIME_SUBTRACT`
- 大写宏：`INT64_FORMAT`
- 大写宏：`INT_MAX`
- 大写宏：`LASTOID`
- 大写宏：`LAST_ERROR_MESSAGE`
- 大写宏：`LAST_ERROR_SQLSTATE`
- 大写宏：`MERGE`
- 大写宏：`NULL`
- 大写宏：`ON_ERROR_STOP`
- 大写宏：`OUT`
- 大写宏：`PGRES_BAD_RESPONSE`
- 大写宏：`PGRES_COMMAND_OK`
- 大写宏：`PGRES_COPY_BOTH`
- 大写宏：`PGRES_COPY_IN`
- 大写宏：`PGRES_COPY_OUT`
- 大写宏：`PGRES_EMPTY_QUERY`
- 大写宏：`PGRES_FATAL_ERROR`
- 大写宏：`PGRES_NONFATAL_ERROR`
- 大写宏：`PGRES_PIPELINE_ABORTED`
- 大写宏：`PGRES_PIPELINE_SYNC`
- 大写宏：`PGRES_TUPLES_CHUNK`
- 大写宏：`PGRES_TUPLES_OK`
- 大写宏：`PG_DIAG_MESSAGE_PRIMARY`
- 大写宏：`PG_DIAG_SQLSTATE`
- 大写宏：`PG_USED_FOR_ASSERTS_ONLY`
- 大写宏：`PID`
- 大写宏：`PIPELINE_COMMAND_COUNT`
- 大写宏：`PIPELINE_RESULT_COUNT`
- 大写宏：`PIPELINE_SYNC_COUNT`
- 大写宏：`PQTRANS_ACTIVE`
- 大写宏：`PQTRANS_IDLE`
- 大写宏：`PQTRANS_INERROR`
- 大写宏：`PQTRANS_INTRANS`
- 大写宏：`PQTRANS_UNKNOWN`
- 大写宏：`PQ_PIPELINE_OFF`
- 大写宏：`PREPARE`
- 大写宏：`PRINT_HTML`
- 大写宏：`PSCAN_BACKSLASH`
- 大写宏：`PSCAN_EOL`
- 大写宏：`PSCAN_INCOMPLETE`
- 大写宏：`PSCAN_SEMICOLON`
- 大写宏：`PSQL_ECHO_ALL`
- 大写宏：`PSQL_ECHO_ERRORS`
- 大写宏：`PSQL_ECHO_QUERIES`
- 大写宏：`PSQL_ERROR_ROLLBACK_OFF`
- 大写宏：`PSQL_ERROR_ROLLBACK_ON`
- 大写宏：`PSQL_SEND_END_PIPELINE_MODE`
- 大写宏：`PSQL_SEND_EXTENDED_CLOSE`
- 大写宏：`PSQL_SEND_EXTENDED_PARSE`
- 大写宏：`PSQL_SEND_EXTENDED_QUERY_PARAMS`
- 大写宏：`PSQL_SEND_EXTENDED_QUERY_PREPARED`
- 大写宏：`PSQL_SEND_FLUSH`
- 大写宏：`PSQL_SEND_FLUSH_REQUEST`
- 大写宏：`PSQL_SEND_GET_RESULTS`
- 大写宏：`PSQL_SEND_PIPELINE_SYNC`
- 大写宏：`PSQL_SEND_QUERY`
- 大写宏：`PSQL_SEND_START_PIPELINE_MODE`
- 大写宏：`QUERY`
- 大写宏：`REINDEX`
- 大写宏：`RELEASE`
- 大写宏：`RETURNING`
- 大写宏：`ROLLBACK`
- 大写宏：`ROW_COUNT`
- 大写宏：`SAVEPOINT`
- 大写宏：`SELECT`
- 大写宏：`SET`
- 大写宏：`SHELL_ERROR`
- 大写宏：`SHELL_EXIT_CODE`
- 大写宏：`SHOW_ALL_RESULTS`
- 大写宏：`SIGINT`
- 大写宏：`SQLSTATE`
- 大写宏：`START`
- 大写宏：`STATEMENT`
- 大写宏：`STDIN`
- 大写宏：`SYSTEM`
- 大写宏：`TABLE`
- 大写宏：`TABLESPACE`
- 大写宏：`TRANSACTION`
- 大写宏：`TUPLES_OK`
- 大写宏：`UNIQUE`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`XXX`
- 外部类型：`Abandon`
- 外部类型：`Above`
- 外部类型：`Additionally`
- 外部类型：`After`
- 外部类型：`All`
- 外部类型：`An`
- 外部类型：`Asynchronous`
- 外部类型：`Attempting`
- 外部类型：`But`
- 外部类型：`Call`
- 外部类型：`CancelRequested`
- 外部类型：`Cap`
- 外部类型：`Check`
- 外部类型：`Checking`
- 外部类型：`Clear`
- 外部类型：`ClearOrSaveResult`
- 外部类型：`Column`
- 外部类型：`Commands`
- 外部类型：`Consume`
- 外部类型：`Copy`
- 外部类型：`Decrease`
- 外部类型：`Default`
- 外部类型：`Describe`
- 外部类型：`Display`
- 外部类型：`Do`
- 外部类型：`End`
- 外部类型：`Error`
- 外部类型：`Even`
- 外部类型：`ExecStatusType`
- 外部类型：`Failed`
- 外部类型：`Fetch`
- 外部类型：`Fine`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Forbid`
- 外部类型：`Forcing`
- 外部类型：`Found`
- 外部类型：`Get`
- 外部类型：`Guard`
- 外部类型：`Hence`
- 外部类型：`If`
- 外部类型：`Improving`
- 外部类型：`In`
- 外部类型：`Instead`
- 外部类型：`It`
- 外部类型：`Keep`
- 外部类型：`MainLoop`
- 外部类型：`Must`
- 外部类型：`No`
- 外部类型：`Normally`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`Otherwise`
- 外部类型：`Outside`
- 外部类型：`PGTransactionStatusType`
- 外部类型：`PGnotify`
- 外部类型：`PGresult`
- 外部类型：`PQExpBuffer`
- 外部类型：`PQExpBufferData`
- 外部类型：`PQgetResult`
- 外部类型：`PQresultStatus`
- 外部类型：`Parse`
- 外部类型：`Pipeline`
- 外部类型：`Possible`
- 外部类型：`Prevent`
- 外部类型：`PrintQueryResult`
- 外部类型：`PrintQueryStatus`
- 外部类型：`Probably`
- 外部类型：`PsqlScanResult`
- 外部类型：`PsqlScanState`
- 外部类型：`Query`
- 外部类型：`Re`
- 外部类型：`ReadyForQuery`
- 外部类型：`Record`
- 外部类型：`Release`
- 外部类型：`Repeat`
- 外部类型：`Replace`
- 外部类型：`Report`
- 外部类型：`Reset`
- 外部类型：`Restore`
- 外部类型：`Return`
- 外部类型：`Running`
- 外部类型：`Select`
- 外部类型：`SendQuery`
- 外部类型：`SetResultVariables`
- 外部类型：`Single`
- 外部类型：`So`
- 外部类型：`Some`
- 外部类型：`Succeeded`
- 外部类型：`Such`
- 外部类型：`Suppress`
- 外部类型：`Sync`
- 外部类型：`SyncVariables`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`These`
- 外部类型：`This`
- 外部类型：`Time`
- 外部类型：`To`
- 外部类型：`Transaction`
- 外部类型：`TransactionStmt`
- 外部类型：`Transition`
- 外部类型：`Type`
- 外部类型：`Update`
- 外部类型：`We`
- 外部类型：`While`
- 外部类型：`With`
- 外部类型：`Within`
- 外部类型：`You`
- 外部类型：`promptStatus_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9babe26aed` → 本草稿移入 `cases/defect/auto-postgres-9babe26aed/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
