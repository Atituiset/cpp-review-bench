// AUTO-DRAFT from postgres/postgres PR #9f6cbe516a97b86d400e4a239443cf92d19c8f4c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
typedef struct PublicationRelKind
{
	RangeVar   *rv;
	char		relkind;
} PublicationRelKind;
/* …（同文件无关代码省略）… */
			foreach_ptr(PublicationRelKind, pubrelinfo, pubrels)
			{
				Oid			relid;
				char		relkind;
				RangeVar   *rv = pubrelinfo->rv;

				relid = RangeVarGetRelid(rv, AccessShareLock, false);
				relkind = get_rel_relkind(relid);

				/* Check that the relation can be replicated into. */
				CheckSubscriptionTargetRel(relid, pubrelinfo->relkind,
										   rv->schemaname, rv->relname);
				has_tables |= (relkind != RELKIND_SEQUENCE);
				AddSubscriptionRelState(subid, relid, relation_state,
										InvalidXLogRecPtr, true);
			}
/* …（同文件无关代码省略）… */
	char	   *subname;
	char	   *conninfo = NULL;
	char	   *slotname;
	List	   *subworkers;
	ListCell   *lc;
	char		originname[NAMEDATALEN];
	char	   *err = NULL;
/* …（同文件无关代码省略）… */
	 * New workers won't be started because we hold an exclusive lock on the
	 * subscription till the end of the transaction.
	 */
	subworkers = logicalrep_workers_find(subid, false, true);
	foreach(lc, subworkers)
	{
		LogicalRepWorker *w = (LogicalRepWorker *) lfirst(lc);

		logicalrep_worker_stop(w->type, w->subid, w->relid);
	}
	list_free(subworkers);

	/*
	 * Disallow dropping a subscription that has a conflict log table while it
/* …（同文件无关代码省略）… */
	 */
	if (OidIsValid(form->subconflictlogrelid))
	{
		List	   *subworkers;

		/*
		 * Stop all the subscription workers before checking for prepared
		 * transactions or locking the conflict log table. Otherwise, a
/* …（同文件无关代码省略）… */
		 * command later fails (for example, because prepared transactions
		 * exist), the launcher will simply restart them.
		 */
		subworkers = logicalrep_workers_find(form->oid, false, true);
		foreach_ptr(LogicalRepWorker, w, subworkers)
			logicalrep_worker_stop(w->type, w->subid, w->relid);

		/*
		 * Reset the apply worker's last-start time so that the launcher will
		 * restart it without waiting for wal_retrieve_retry_interval, as
		 * apply_worker_exit() would have done.
		 */
		if (subworkers != NIL)
			ApplyLauncherForgetWorkerStartTime(form->oid);

		list_free(subworkers);

		/*
		 * Disallow changing the owner when prepared transactions exist, as a
