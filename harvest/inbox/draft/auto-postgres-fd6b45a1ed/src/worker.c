// AUTO-DRAFT from postgres/postgres PR #b2752d5040b1404068220af9e796a3b6d45e89f7
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <time.h>

static void
apply_worker_exit(void)
{
	if (am_parallel_apply_worker())
	{
		/*
		 * Don't stop the parallel apply worker as the leader will detect the
		 * subscription parameter change and restart logical replication later
		 * anyway. This also prevents the leader from reporting errors when
		 * trying to communicate with a stopped parallel apply worker, which
		 * would accidentally disable subscriptions if disable_on_error was
		 * set.
		 */
		return;
	}

	/*
	 * Reset the last-start time for this apply worker so that the launcher
	 * will restart it without waiting for wal_retrieve_retry_interval if the
	 * subscription is still active, and so that we won't leak that hash table
	 * entry if it isn't.
	 */
	if (am_leader_apply_worker())
		ApplyLauncherForgetWorkerStartTime(MyLogicalRepWorker->subid);

	proc_exit(0);
}
/* …（同文件无关代码省略）… */
		apply_worker_exit();
	}

	/*
	 * May raise error for server-based subscriptions, so build conninfo after
	 * checking that the subscription is enabled. Build in transaction context
