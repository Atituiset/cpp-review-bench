// AUTO-DRAFT from postgres/postgres PR #dd4b3eb20346bcffb7d44a3a935b6e6e252663b6
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
	 * Find all relations nullable by the join.  If that includes the source
	 * relation, and it is itself a join, we must include all relations under
	 * it, since there may be Vars above the new join referring to relations
	 * under the source join.  That cannot happen for the target relation,
	 * even if it's an expanded view subquery.
	 */
	if (jointype == JOIN_LEFT)
		nullable_relids = get_relids_in_jointree(source, true, true);
	else if (jointype == JOIN_RIGHT)
		nullable_relids = bms_make_singleton(parse->mergeTargetRelation);
	else if (jointype == JOIN_FULL)
	{
		nullable_relids = get_relids_in_jointree(source, true, true);
		nullable_relids = bms_add_member(nullable_relids,
										 parse->mergeTargetRelation);
	}
	else
		nullable_relids = NULL;
/* …（同文件无关代码省略）… */
Relids
get_relids_in_jointree(Node *jtnode, bool include_outer_joins,
					   bool include_inner_joins)
{
	Relids		result = NULL;

	if (jtnode == NULL)
		return result;
	if (IsA(jtnode, RangeTblRef))
	{
		int			varno = ((RangeTblRef *) jtnode)->rtindex;

		result = bms_make_singleton(varno);
	}
	else if (IsA(jtnode, FromExpr))
	{
		FromExpr   *f = (FromExpr *) jtnode;
		ListCell   *l;

		foreach(l, f->fromlist)
		{
			result = bms_join(result,
							  get_relids_in_jointree(lfirst(l),
													 include_outer_joins,
													 include_inner_joins));
		}
	}
	else if (IsA(jtnode, JoinExpr))
	{
		JoinExpr   *j = (JoinExpr *) jtnode;

		result = get_relids_in_jointree(j->larg,
										include_outer_joins,
										include_inner_joins);
		result = bms_join(result,
						  get_relids_in_jointree(j->rarg,
												 include_outer_joins,
												 include_inner_joins));
		if (j->rtindex)
		{
			if (j->jointype == JOIN_INNER)
			{
				if (include_inner_joins)
					result = bms_add_member(result, j->rtindex);
			}
			else
			{
				if (include_outer_joins)
					result = bms_add_member(result, j->rtindex);
			}
		}
	}
	else
		elog(ERROR, "unrecognized node type: %d",
			 (int) nodeTag(jtnode));
	return result;
}
