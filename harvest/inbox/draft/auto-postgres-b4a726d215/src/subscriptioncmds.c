// AUTO-DRAFT from postgres/postgres PR #c9bd897066dbd77f62a9c8101e325f561697a686
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
{
	Form_pg_subscription form = (Form_pg_subscription) GETSTRUCT(tup);
	AclResult	aclresult;
	HeapTuple	curtup = tup;
#ifdef USE_ASSERT_CHECKING
	LOCKTAG		tag;

/* …（同文件无关代码省略）… */
	 */
	if (OidIsValid(form->subconflictlogrelid))
	{
		Oid			subid = form->oid;

		ATExecChangeOwner(form->subconflictlogrelid, newOwnerId, true,
						  AccessExclusiveLock);

		/*
		 * The row may have been updated while we waited for the lock, so
		 * update its current version.
		 */
		curtup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
		if (!HeapTupleIsValid(curtup))
			elog(ERROR, "cache lookup failed for subscription %u", subid);
		form = (Form_pg_subscription) GETSTRUCT(curtup);
	}

	form->subowner = newOwnerId;
	CatalogTupleUpdate(rel, &curtup->t_self, curtup);

	/* Update owner dependency reference */
	changeDependencyOnOwner(SubscriptionRelationId,
/* …（同文件无关代码省略）… */
	/* Wake up related background processes to handle this change quickly. */
	ApplyLauncherWakeupAtCommit();
	LogicalRepWorkersWakeupAtCommit(form->oid);

	if (curtup != tup)
		heap_freetuple(curtup);
}

/*
