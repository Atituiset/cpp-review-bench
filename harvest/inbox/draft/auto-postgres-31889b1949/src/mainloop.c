// AUTO-DRAFT from postgres/postgres PR #e86c181b76c19b842195ba6006739d3844d5ddbe
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stdio.h>
  // <<< BUG ANCHOR
		 */
		if (CancelRequested)
		{
			if (!pset.cur_cmd_interactive)
			{
				/*
				 * You get here if you stopped a script with Ctrl-C.
				 */
				successResult = EXIT_USER;
				break;
/* …（同文件无关代码省略）… */
		/* Did the user hit Ctrl-C while we were waiting for input? */
		if (prompt_ctx.canceled)
		{
			/* reset parsing state */
			psql_scan_finish(scan_state);
			psql_scan_reset(scan_state);
			resetPQExpBuffer(query_buf);
			resetPQExpBuffer(history_buf);
			count_eof = 0;
			slashCmdStatus = PSQL_CMD_UNKNOWN;
			prompt_status = PROMPT_READY;
			need_redisplay = false;
			pset.stmt_lineno = 1;

			if (pset.cur_cmd_interactive)
			{
				CancelRequested = false;
				putc('\n', stdout);

				/*
/* …（同文件无关代码省略）… */
					pg_log_error("\\if: escaped");
					conditional_stack_pop(cond_stack);
				}
				continue;
			}
			else
			{
				/*
				 * leave CancelRequested set, so that any enclosing scripts
				 * are aborted too.
				 */
				successResult = EXIT_USER;
				break;
			}
		}

		/*
/* …（同文件无关代码省略）… */
		success = true;
		line_saved_in_history = false;

		while (success || !die_on_error)
		{
			PsqlScanResult scan_result;
			promptStatus_t prompt_tmp = prompt_status;
