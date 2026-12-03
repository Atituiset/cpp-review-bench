// AUTO-DRAFT from postgres/postgres PR #9774003d95385e129e5f2b31c28d7bfe96a76b16
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
 * outer_is_left flag is used to identify which side we should look at:
 * left side if outer_is_left is false, right side if it is true.
 *
 * The caller need only supply equality conditions arising from joins;
 * this routine automatically adds in any usable baserestrictinfo clauses.
 * (Note that the passed-in restrictlist will be destructively modified!)
 *
 * If extra_clauses isn't NULL, return baserestrictinfo clauses which were used
 * to derive uniqueness.
 */
bool
relation_has_unique_index_for(PlannerInfo *root, RelOptInfo *rel,
							  List *restrictlist, List **extra_clauses)
{
	ListCell   *ic;

/* …（同文件无关代码省略）… */
		return false;

	/*
	 * Examine the rel's restriction clauses for usable var = const clauses
	 * that we can add to the restrictlist.
	 */
	foreach(ic, rel->baserestrictinfo)
	{
		RestrictInfo *restrictinfo = (RestrictInfo *) lfirst(ic);

/* …（同文件无关代码省略）… */
	{
		IndexOptInfo *ind = (IndexOptInfo *) lfirst(ic);
		int			c;
		List	   *exprs = NIL;

		/*
		 * If the index is not unique, or not immediately enforced, or if it's
/* …（同文件无关代码省略）… */
					rexpr = get_leftop(rinfo->clause);

				if (match_index_to_operand(rexpr, c, ind))
				{
					if (bms_membership(rinfo->clause_relids) == BMS_SINGLETON)
					{
						MemoryContext oldMemCtx =
							MemoryContextSwitchTo(root->planner_cxt);

						/*
						 * Add filter clause into a list allowing caller to
						 * know if uniqueness have made not only by join
						 * clauses.
						 */
						Assert(bms_is_empty(rinfo->left_relids) ||
							   bms_is_empty(rinfo->right_relids));
						if (extra_clauses)
							exprs = lappend(exprs, rinfo);
						MemoryContextSwitchTo(oldMemCtx);
					}

					break;		/* found a match; column is unique */
				}
			}

			if (lc == NULL)
/* …（同文件无关代码省略）… */

		/* Matched all key columns of this index? */
		if (c == ind->nkeycolumns)
		{
			if (extra_clauses)
				*extra_clauses = exprs;
			return true;
		}
	}

	return false;
/* …（同文件无关代码省略）… */
bool
match_index_to_operand(Node *operand,
					   int indexcol,
					   IndexOptInfo *index)
{
	int			indkey;

	/*
	 * Ignore any PlaceHolderVar node contained in the operand.  This is
	 * needed to be able to apply indexscanning in cases where the operand (or
	 * a subtree) has been wrapped in PlaceHolderVars to enforce separate
	 * identity or as a result of outer joins.
	 */
	operand = strip_noop_phvs(operand);

	/*
	 * Ignore any RelabelType node above the operand.  This is needed to be
	 * able to apply indexscanning in binary-compatible-operator cases.
	 *
	 * Note: we must handle nested RelabelType nodes here.  While
	 * eval_const_expressions() will have simplified them to at most one
	 * layer, our prior stripping of PlaceHolderVars may have brought separate
	 * RelabelTypes into adjacency.
	 */
	while (operand && IsA(operand, RelabelType))
		operand = (Node *) ((RelabelType *) operand)->arg;

	indkey = index->indexkeys[indexcol];
	if (indkey != 0)
	{
		/*
		 * Simple index column; operand must be a matching Var.
		 */
		if (operand && IsA(operand, Var) &&
			index->rel->relid == ((Var *) operand)->varno &&
			indkey == ((Var *) operand)->varattno &&
			((Var *) operand)->varnullingrels == NULL)
			return true;
	}
	else
	{
		/*
		 * Index expression; find the correct expression.  (This search could
		 * be avoided, at the cost of complicating all the callers of this
		 * routine; doesn't seem worth it.)
		 */
		ListCell   *indexpr_item;
		int			i;
		Node	   *indexkey;

		indexpr_item = list_head(index->indexprs);
		for (i = 0; i < indexcol; i++)
		{
			if (index->indexkeys[i] == 0)
			{
				if (indexpr_item == NULL)
					elog(ERROR, "wrong number of index expressions");
				indexpr_item = lnext(index->indexprs, indexpr_item);
			}
		}
		if (indexpr_item == NULL)
			elog(ERROR, "wrong number of index expressions");
		indexkey = (Node *) lfirst(indexpr_item);

		/*
		 * Does it match the operand?  Again, strip any relabeling.
		 */
		if (indexkey && IsA(indexkey, RelabelType))
			indexkey = (Node *) ((RelabelType *) indexkey)->arg;

		if (equal(indexkey, operand))
			return true;
	}

	return false;
}
