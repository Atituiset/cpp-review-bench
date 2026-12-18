// AUTO-DRAFT from postgres/postgres PR #72d05da5902a1bff3fdbe4dd6d9d322ff80d5758
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
}

/*
 * Internal workhorse for changing a subscription owner
 */
static void
AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
{
	Form_pg_subscription form;
	AclResult	aclresult;
	HeapTuple	curtup = tup;

	form = (Form_pg_subscription) GETSTRUCT(tup);

	/* Must only alter subscriptions belonging to the current database. */
	Assert(form->subdbid == MyDatabaseId);

	if (form->subowner == newOwnerId)
		return;

	if (!object_ownercheck(SubscriptionRelationId, form->oid, GetUserId()))
		aclcheck_error(ACLCHECK_NOT_OWNER, OBJECT_SUBSCRIPTION,
					   NameStr(form->subname));

	/*
	 * Don't allow non-superuser modification of a subscription with
	 * password_required=false.
/* …（同文件无关代码省略）… */

	/*
	 * Update owner of the conflict log table first, if it exists, before
	 * updating the subscription's row. Changing its owner can wait for a
	 * prepared transaction of this subscription that holds a lock on it. If
	 * we had already updated the row, the apply worker could wait for us when
	 * it updates the row itself, e.g. to disable the subscription after an
	 * error, while we wait for the prepared transaction to be resolved by the
	 * apply worker.
	 */
	if (OidIsValid(form->subconflictlogrelid))
	{
/* …（同文件无关代码省略）… */
	HeapTuple	tup;
	Relation	rel;
	ObjectAddress address;
	Form_pg_subscription form;

	rel = table_open(SubscriptionRelationId, RowExclusiveLock);

	tup = SearchSysCacheCopy2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
							  CStringGetDatum(name));

	if (!HeapTupleIsValid(tup))
		ereport(ERROR,
				(errcode(ERRCODE_UNDEFINED_OBJECT),
				 errmsg("subscription \"%s\" does not exist", name)));

	form = (Form_pg_subscription) GETSTRUCT(tup);
	subid = form->oid;

	AlterSubscriptionOwner_internal(rel, tup, newOwnerId);

	ObjectAddressSet(address, SubscriptionRelationId, subid);

	heap_freetuple(tup);

	table_close(rel, RowExclusiveLock);
/* …（同文件无关代码省略）… */
{
	HeapTuple	tup;
	Relation	rel;
	Form_pg_subscription form;

	rel = table_open(SubscriptionRelationId, RowExclusiveLock);

	tup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));

	if (!HeapTupleIsValid(tup))
		ereport(ERROR,
				(errcode(ERRCODE_UNDEFINED_OBJECT),
				 errmsg("subscription with OID %u does not exist", subid)));

	form = (Form_pg_subscription) GETSTRUCT(tup);

	/*
	 * Don't process subscriptions belonging to other databases. While
	 * pg_subscription is a shared catalog, subscriptions refer to db-local
	 * objects which exist only in the database identified by subdbid.
	 */
	if (form->subdbid == MyDatabaseId)
		AlterSubscriptionOwner_internal(rel, tup, newOwnerId);

	heap_freetuple(tup);
