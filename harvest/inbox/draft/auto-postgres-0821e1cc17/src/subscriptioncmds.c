// AUTO-DRAFT from postgres/postgres PR #65018c398ddeef5c9224b9ad957029cfbbf19e40
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR

	rel = table_open(SubscriptionRelationId, RowExclusiveLock);

	/* Fetch the existing tuple. */
	tup = SearchSysCacheCopy2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
							  CStringGetDatum(stmt->subname));

	if (!HeapTupleIsValid(tup))
		ereport(ERROR,
				(errcode(ERRCODE_UNDEFINED_OBJECT),
				 errmsg("subscription \"%s\" does not exist",
						stmt->subname)));

	form = (Form_pg_subscription) GETSTRUCT(tup);
	subid = form->oid;

	/* must be owner */
	if (!object_ownercheck(SubscriptionRelationId, subid, GetUserId()))
/* …（同文件无关代码省略）… */
				 errmsg("password_required=false is superuser-only"),
				 errhint("Subscriptions with the password_required option set to false may only be created or modified by the superuser.")));

	/* Lock the subscription so nobody else can do anything with it. */
	LockSharedObject(SubscriptionRelationId, subid, 0, AccessExclusiveLock);

	/* Form a new tuple. */
	memset(values, 0, sizeof(values));
	memset(nulls, false, sizeof(nulls));
	memset(replaces, false, sizeof(replaces));

	ObjectAddressSet(myself, SubscriptionRelationId, subid);

	switch (stmt->kind)
	{
		case ALTER_SUBSCRIPTION_OPTIONS:
/* …（同文件无关代码省略）… */
static void
drop_sub_conflict_log_table(Oid subid, char *subname, Oid subconflictlogrelid,
							DropBehavior behavior, bool is_drop_sub)
{
	/* Drop any dependent conflict log table */
	if (OidIsValid(subconflictlogrelid))
	{
		ObjectAddress object;
		char	   *conflictrelname;

		conflictrelname = get_rel_name(subconflictlogrelid);
		if (conflictrelname == NULL)
			elog(ERROR, "cache lookup failed for relation %u",
				 subconflictlogrelid);

		if (is_drop_sub)
		{
			/*
			 * The subscription is being dropped, so drop the table through it
			 * as its internal part.
			 *
			 * By using PERFORM_DELETION_SKIP_ORIGINAL, we ensure that only
			 * the conflict log table is deleted while the subscription
			 * remains.
			 */
			ObjectAddressSet(object, SubscriptionRelationId, subid);
			performDeletion(&object, behavior,
							PERFORM_DELETION_INTERNAL |
							PERFORM_DELETION_SKIP_ORIGINAL);
		}
		else
		{
			/*
			 * The subscription stays, so drop only the table, and a RESTRICT
			 * failure names the table rather than the subscription. Remove
			 * the internal dependency first, or the table can't be dropped
			 * without the subscription.
			 */
			deleteDependencyRecordsForSpecific(RelationRelationId,
											   subconflictlogrelid,
											   DEPENDENCY_INTERNAL,
											   SubscriptionRelationId,
											   subid);
			CommandCounterIncrement();

			ObjectAddressSet(object, RelationRelationId, subconflictlogrelid);
			performDeletion(&object, behavior, PERFORM_DELETION_INTERNAL);
		}

		ereport(NOTICE,
				errmsg("dropped conflict log table \"%s\" for subscription \"%s\"",
					   get_qualified_objname(PG_CONFLICT_NAMESPACE, conflictrelname),
					   subname));
	}
}
/* …（同文件无关代码省略）… */
	 */
	rel = table_open(SubscriptionRelationId, RowExclusiveLock);

	tup = SearchSysCache2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
						  CStringGetDatum(stmt->subname));

	if (!HeapTupleIsValid(tup))
	{
		table_close(rel, NoLock);

		if (!stmt->missing_ok)
			ereport(ERROR,
					(errcode(ERRCODE_UNDEFINED_OBJECT),
					 errmsg("subscription \"%s\" does not exist",
							stmt->subname)));
		else
			ereport(NOTICE,
					(errmsg("subscription \"%s\" does not exist, skipping",
							stmt->subname)));

		return;
	}

	datum = SysCacheGetAttr(SUBSCRIPTIONOID, tup,
							Anum_pg_subscription_subconninfo, &isnull);
	if (!isnull)
		subconninfo = TextDatumGetCString(datum);

	form = (Form_pg_subscription) GETSTRUCT(tup);
	subid = form->oid;
	subowner = form->subowner;
	subserver = form->subserver;
	subconflictlogrelid = form->subconflictlogrelid;
/* …（同文件无关代码省略）… */
	/* DROP hook for the subscription being removed */
	InvokeObjectDropHook(SubscriptionRelationId, subid, 0);

	/*
	 * Lock the subscription so nobody else can do anything with it (including
	 * the replication workers).
	 */
	LockSharedObject(SubscriptionRelationId, subid, 0, AccessExclusiveLock);

	/* Get subname */
	datum = SysCacheGetAttrNotNull(SUBSCRIPTIONOID, tup,
								   Anum_pg_subscription_subname);
/* …（同文件无关代码省略）… */
	if (slotname)
		PreventInTransactionBlock(isTopLevel, "DROP SUBSCRIPTION");

	ObjectAddressSet(myself, SubscriptionRelationId, subid);
	EventTriggerSQLDropAddObject(&myself, true, true);

	/* Remove the tuple from catalog. */
	CatalogTupleDelete(rel, &tup->t_self);

	ReleaseSysCache(tup);

	/*
	 * Stop all the subscription workers immediately.
	 *
/* …（同文件无关代码省略）… */
	drop_sub_conflict_log_table(subid, subname, subconflictlogrelid,
								stmt->behavior, true);

	/*
	 * Remove the no-longer-useful entry in the launcher's table of apply
	 * worker start times.
