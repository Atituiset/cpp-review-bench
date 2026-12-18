// AUTO-DRAFT from postgres/postgres PR #b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
typedef struct
{
	ParseState *pstate;
	Query	   *qry;
	bool		hasJoinRTEs;
	List	   *groupClauses;	/* list of TargetEntry */
	List	   *groupClauseCommonVars;	/* list of Vars */
	List	   *groupClauseSubLevels;	/* list of lists of TargetEntry */
	List	   *gset_common;	/* integer list of sortgrouprefs */
	bool		have_non_var_grouping;
	List	  **func_grouped_rels;
	int			sublevels_up;
	bool		in_agg_direct_args;
} substitute_grouped_columns_context;
/* …（同文件无关代码省略）… */

	if (node == NULL)
		return NULL;

	if (IsA(node, Aggref))
	{
/* …（同文件无关代码省略）… */
			return node;
	}

	/*
	 * If we have any GROUP BY items that are not simple Vars, check to see if
	 * subexpression as a whole matches any GROUP BY item. We need to do this
	 * at every recursion level so that we recognize GROUPed-BY expressions
	 * before reaching variables within them.  (Since this approach is pretty
	 * expensive, we don't do it this way if the items are all simple Vars.)
	 */
	if (context->have_non_var_grouping)
	{
/* …（同文件无关代码省略）… */
			TargetEntry *tle = (TargetEntry *) lfirst(gl);

			attnum++;
			if (equal(node, tle->expr))
			{
				/* acceptable, replace it with a GROUP Var */
				return (Node *) buildGroupedVar(attnum,
/* …（同文件无关代码省略）… */
		}
	}

	/*
	 * Constants are always acceptable.  We have to do this after we checked
	 * the subexpression as a whole for a match, because it is possible that
	 * we have GROUP BY items that are constants, and the constants would
	 * become not so constant after the grouping step.
	 */
	if (IsA(node, Const) ||
		IsA(node, Param))
		return node;

	/*
	 * If we have an ungrouped Var of the original query level, we have a
	 * failure.  Vars below the original query level are not a problem, and
/* …（同文件无关代码省略）… */
static Var *
buildGroupedVar(int attnum, Index ressortgroupref,
				substitute_grouped_columns_context *context)
{
	Var		   *var;
	ParseNamespaceItem *grouping_nsitem = context->pstate->p_grouping_nsitem;
	ParseNamespaceColumn *nscol = grouping_nsitem->p_nscolumns + attnum - 1;

	Assert(nscol->p_varno == grouping_nsitem->p_rtindex);
	Assert(nscol->p_varattno == attnum);
	var = makeVar(nscol->p_varno,
				  nscol->p_varattno,
				  nscol->p_vartype,
				  nscol->p_vartypmod,
				  nscol->p_varcollid,
				  context->sublevels_up);
	/* makeVar doesn't offer parameters for these, so set by hand: */
	var->varnosyn = nscol->p_varnosyn;
	var->varattnosyn = nscol->p_varattnosyn;

	if (context->qry->groupingSets &&
		!list_member_int(context->gset_common, ressortgroupref))
		var->varnullingrels =
			bms_add_member(var->varnullingrels, grouping_nsitem->p_rtindex);

	return var;
}
