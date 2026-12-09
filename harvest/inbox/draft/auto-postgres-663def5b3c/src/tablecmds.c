// AUTO-DRAFT from postgres/postgres PR #7b26e7981ae4ee99c42bd1ac6dec42c53a039e5c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
static char *
decompile_conbin(HeapTuple contup, TupleDesc tupdesc)
{
	Form_pg_constraint con;
	bool		isnull;
	Datum		attr;
	Datum		expr;

	con = (Form_pg_constraint) GETSTRUCT(contup);
	attr = heap_getattr(contup, Anum_pg_constraint_conbin, tupdesc, &isnull);
	if (isnull)
		elog(ERROR, "null conbin for constraint %u", con->oid);

	expr = DirectFunctionCall2(pg_get_expr, attr,
							   ObjectIdGetDatum(con->conrelid));
	return TextDatumGetCString(expr);
}
/* …（同文件无关代码省略）… */
static bool
constraints_equivalent(HeapTuple a, HeapTuple b, TupleDesc tupleDesc)
{
	Form_pg_constraint acon = (Form_pg_constraint) GETSTRUCT(a);
	Form_pg_constraint bcon = (Form_pg_constraint) GETSTRUCT(b);

	if (acon->condeferrable != bcon->condeferrable ||
		acon->condeferred != bcon->condeferred ||
		strcmp(decompile_conbin(a, tupleDesc),
			   decompile_conbin(b, tupleDesc)) != 0)
		return false;
	else
		return true;
}
/* …（同文件无关代码省略）… */
 * Currently all constraints in parent must be present in the child. One day we
 * may consider adding new constraints like CREATE TABLE does.
 *
 * XXX This is O(N^2) which may be an issue with tables with hundreds of
 * constraints. As long as tables have more like 10 constraints it shouldn't be
 * a problem though. Even 100 constraints ought not be the end of the world.
 *
 * XXX See MergeWithExistingConstraint too if you change this code.
 */
static void
MergeConstraintsIntoExisting(Relation child_rel, Relation parent_rel)
{
	Relation	constraintrel;
	SysScanDesc parent_scan;
	ScanKeyData parent_key;
	HeapTuple	parent_tuple;
	Oid			parent_relid = RelationGetRelid(parent_rel);
	AttrMap    *attmap;

	constraintrel = table_open(ConstraintRelationId, RowExclusiveLock);

/* …（同文件无关代码省略）… */
	parent_scan = systable_beginscan(constraintrel, ConstraintRelidTypidNameIndexId,
									 true, NULL, 1, &parent_key);

	attmap = build_attrmap_by_name(RelationGetDescr(parent_rel),
								   RelationGetDescr(child_rel),
								   true);

	while (HeapTupleIsValid(parent_tuple = systable_getnext(parent_scan)))
	{
		Form_pg_constraint parent_con = (Form_pg_constraint) GETSTRUCT(parent_tuple);
		SysScanDesc child_scan;
		ScanKeyData child_key;
		HeapTuple	child_tuple;
		AttrNumber	parent_attno;
		bool		found = false;

		if (parent_con->contype != CONSTRAINT_CHECK &&
			parent_con->contype != CONSTRAINT_NOTNULL)
/* …（同文件无关代码省略）… */
		else
			parent_attno = InvalidAttrNumber;

		/* Search for a child constraint matching this one */
		ScanKeyInit(&child_key,
					Anum_pg_constraint_conrelid,
					BTEqualStrategyNumber, F_OIDEQ,
					ObjectIdGetDatum(RelationGetRelid(child_rel)));
		child_scan = systable_beginscan(constraintrel, ConstraintRelidTypidNameIndexId,
										true, NULL, 1, &child_key);

		while (HeapTupleIsValid(child_tuple = systable_getnext(child_scan)))
		{
			Form_pg_constraint child_con = (Form_pg_constraint) GETSTRUCT(child_tuple);
			HeapTuple	child_copy;

			if (child_con->contype != parent_con->contype)
				continue;

			/*
			 * CHECK constraint are matched by constraint name, NOT NULL ones
			 * by attribute number.
			 */
			if (child_con->contype == CONSTRAINT_CHECK)
			{
				if (strcmp(NameStr(parent_con->conname),
						   NameStr(child_con->conname)) != 0)
					continue;
			}
			else if (child_con->contype == CONSTRAINT_NOTNULL)
			{
				Form_pg_attribute parent_attr;
				Form_pg_attribute child_attr;
				AttrNumber	child_attno;

				parent_attr = TupleDescAttr(parent_rel->rd_att, parent_attno - 1);
				child_attno = extractNotNullColumn(child_tuple);
				if (parent_attno != attmap->attnums[child_attno - 1])
					continue;

				child_attr = TupleDescAttr(child_rel->rd_att, child_attno - 1);
				/* there shouldn't be constraints on dropped columns */
				if (parent_attr->attisdropped || child_attr->attisdropped)
					elog(ERROR, "found not-null constraint on dropped columns");
			}

			if (child_con->contype == CONSTRAINT_CHECK &&
				!constraints_equivalent(parent_tuple, child_tuple, RelationGetDescr(constraintrel)))
				ereport(ERROR,
						(errcode(ERRCODE_DATATYPE_MISMATCH),
						 errmsg("child table \"%s\" has different definition for check constraint \"%s\"",
								RelationGetRelationName(child_rel), NameStr(parent_con->conname))));

			/*
			 * If the child constraint is "no inherit" then cannot merge
			 */
			if (child_con->connoinherit)
				ereport(ERROR,
						(errcode(ERRCODE_INVALID_OBJECT_DEFINITION),
						 errmsg("constraint \"%s\" conflicts with non-inherited constraint on child table \"%s\"",
								NameStr(child_con->conname), RelationGetRelationName(child_rel))));

			/*
			 * If the child constraint is "not valid" then cannot merge with a
			 * valid parent constraint
			 */
			if (parent_con->convalidated && child_con->conenforced &&
				!child_con->convalidated)
				ereport(ERROR,
						(errcode(ERRCODE_INVALID_OBJECT_DEFINITION),
						 errmsg("constraint \"%s\" conflicts with NOT VALID constraint on child table \"%s\"",
								NameStr(child_con->conname), RelationGetRelationName(child_rel))));

			/*
			 * A NOT ENFORCED child constraint cannot be merged with an
			 * ENFORCED parent constraint. However, the reverse is allowed,
			 * where the child constraint is ENFORCED.
			 */
			if (parent_con->conenforced && !child_con->conenforced)
				ereport(ERROR,
						(errcode(ERRCODE_INVALID_OBJECT_DEFINITION),
						 errmsg("constraint \"%s\" conflicts with NOT ENFORCED constraint on child table \"%s\"",
								NameStr(child_con->conname), RelationGetRelationName(child_rel))));

			/*
			 * OK, bump the child constraint's inheritance count.  (If we fail
			 * later on, this change will just roll back.)
			 */
			child_copy = heap_copytuple(child_tuple);
			child_con = (Form_pg_constraint) GETSTRUCT(child_copy);

			if (pg_add_s16_overflow(child_con->coninhcount, 1,
									&child_con->coninhcount))
				ereport(ERROR,
						errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
						errmsg("too many inheritance parents"));

			/*
			 * In case of partitions, an inherited constraint must be
			 * inherited only once since it cannot have multiple parents and
			 * it is never considered local.
			 */
			if (parent_rel->rd_rel->relkind == RELKIND_PARTITIONED_TABLE)
			{
				Assert(child_con->coninhcount == 1);
				child_con->conislocal = false;
			}

			CatalogTupleUpdate(constraintrel, &child_copy->t_self, child_copy);
			heap_freetuple(child_copy);

			found = true;
			break;
		}

		systable_endscan(child_scan);

		if (!found)
		{
			if (parent_con->contype == CONSTRAINT_NOTNULL)
				ereport(ERROR,
						errcode(ERRCODE_DATATYPE_MISMATCH),
						errmsg("column \"%s\" in child table \"%s\" must be marked NOT NULL",
							   get_attname(parent_relid,
										   extractNotNullColumn(parent_tuple),
										   false),
							   RelationGetRelationName(child_rel)));

			ereport(ERROR,
					(errcode(ERRCODE_DATATYPE_MISMATCH),
					 errmsg("child table is missing constraint \"%s\"",
							NameStr(parent_con->conname))));
		}
	}

	systable_endscan(parent_scan);
	table_close(constraintrel, RowExclusiveLock);
}

/*
