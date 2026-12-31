// AUTO-DRAFT from postgres/postgres PR #c2d4d393e6d3dd0745c7c54867dc5537508ef7de
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
	Relation	starel;
	Relation	targetrel;
	HeapTuple	statup;

	Oid			atttypid = InvalidOid;
	int32		atttypmod;
/* …（同文件无关代码省略）… */
	 * go away in the middle of restoring its statistics, so error out, which
	 * also rolls back the drop.
	 */
	if (!SearchSysCacheExistsAttName(reloid, attname))
		ereport(ERROR,
				(errcode(ERRCODE_UNDEFINED_COLUMN),
				 errmsg("could not restore statistics for column \"%s\": it was dropped during the import",
						attname)));

	upsert_pg_statistic(starel, statup, values, nulls, replaces);

/* …（同文件无关代码省略）… */
static void
upsert_pg_statistic(Relation starel, HeapTuple oldtup,
					const Datum *values, const bool *nulls, const bool *replaces)
{
	HeapTuple	newtup;

	if (HeapTupleIsValid(oldtup))
	{
		newtup = heap_modify_tuple(oldtup, RelationGetDescr(starel),
								   values, nulls, replaces);
		CatalogTupleUpdate(starel, &newtup->t_self, newtup);
	}
	else
	{
		newtup = heap_form_tuple(RelationGetDescr(starel), values, nulls);
		CatalogTupleInsert(starel, newtup);
	}

	heap_freetuple(newtup);

	CommandCounterIncrement();
}
