// AUTO-DRAFT from postgres/postgres PR #882a01ede806fc8bf6cbe7e90e5ddf57af6261ab
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
			get_timeout_finish_time(STATEMENT_TIMEOUT) < get_timeout_finish_time(LOCK_TIMEOUT))
			lock_timeout_occurred = false;	/* report stmt timeout */

		/*
		 * If we must process an interrupt, either a cancel request or a
		 * timeout, but we're in the state of reading a command from the
		 * client, that means we were too slow to process that interrupt.
		 * There's nothing we can do about that query now, and canceling the
		 * next one would be a mistake; sending an extra error message would
		 * accomplish nothing.  Do nothing in that case.  Otherwise, throw an
		 * appropriate error.
		 */
		if (!DoingCommandRead)
		{
			LockErrorCleanup();

			if (lock_timeout_occurred)
				ereport(ERROR,
						errcode(ERRCODE_LOCK_NOT_AVAILABLE),
						errmsg("canceling statement due to lock timeout"));
			else if (stmt_timeout_occurred)
				ereport(ERROR,
						errcode(ERRCODE_QUERY_CANCELED),
						errmsg("canceling statement due to statement timeout"));
			else if (AmAutoVacuumWorkerProcess())
				ereport(ERROR,
						errcode(ERRCODE_QUERY_CANCELED),
						errmsg("canceling autovacuum task"));
			else
				ereport(ERROR,
						errcode(ERRCODE_QUERY_CANCELED),
						errmsg("canceling statement due to user request"));
		}
	}

/* …（同文件无关代码省略）… */
 * If there's already a timeout running, don't restart the timer.  That
 * enables compromises between accuracy of timeouts and cost of starting a
 * timeout.
 *
 * Restarting the timer if it already fired would lose the indicator, so we
 * don't do anything in that case either.  ProcessInterrupts() will do it when
 * processing the cancel.
 */
static void
enable_statement_timeout(void)
{
	/* must be within an xact */
	Assert(xact_started);

	if (StatementTimeout > 0 &&
		(StatementTimeout < TransactionTimeout || TransactionTimeout == 0))
	{
		/* Start the timer if we can do so without damage. */
		if (!get_timeout_active(STATEMENT_TIMEOUT) &&
			!get_timeout_indicator(STATEMENT_TIMEOUT, false))
			enable_timeout_after(STATEMENT_TIMEOUT, StatementTimeout);
	}
	else
	{
		disable_statement_timeout();
	}
}

/*
 * Disable statement timeout, if active.
 *
 * We preserve the indicator flag: otherwise in the rare case where the
 * timeout fires between get_timeout_active and disable_timeout, we'd lose
 * the knowledge in ProcessInterrupts that the SIGINT came from a statement
 * timeout.
 */
static void
disable_statement_timeout(void)
{
	if (get_timeout_active(STATEMENT_TIMEOUT))
		disable_timeout(STATEMENT_TIMEOUT, true);
}
