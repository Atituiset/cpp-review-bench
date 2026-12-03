// AUTO-DRAFT from postgres/postgres PR #9774003d95385e129e5f2b31c28d7bfe96a76b16
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static bool reduce_semijoin_in_jointree(Node *jtnode, Relids syn_righthand);
static bool rel_supports_distinctness(PlannerInfo *root, RelOptInfo *rel);
static bool rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel,
								List *clause_list, List **extra_clauses);
static DistinctColInfo *distinct_col_search(int colno, List *distinct_cols);
static bool innerrel_is_unique_ext(PlannerInfo *root,
								   Relids joinrelids,
								   Relids outerrelids,
								   RelOptInfo *innerrel,
								   JoinType jointype,
								   List *restrictlist,
								   bool force_cache,
								   List **extra_clauses);
static bool is_innerrel_unique_for(PlannerInfo *root,
								   Relids joinrelids,
								   Relids outerrelids,
								   RelOptInfo *innerrel,
								   JoinType jointype,
								   List *restrictlist,
								   List **extra_clauses);
static Node *remove_rel_from_jointree(Node *jtnode, int relid,
									  Node **orphan_quals, int *nremoved);
static Node *merge_quals(Node *quals1, Node *quals2);
/* …（同文件无关代码省略）… */
	foreach(lc, root->join_info_list)
	{
		SpecialJoinInfo *sjinfo = (SpecialJoinInfo *) lfirst(lc);
		int			innerrelid;
		int			nremoved;
		RangeTblEntry *rte;

		/* Skip if not removable */
		if (!join_is_removable(root, sjinfo))
			continue;

		/*
		 * join_is_removable insists that the join's syntactic righthand side
		 * be a single baserel, so we can implement the removal by dropping
		 * the JoinExpr and everything below its righthand side.
		 */
		innerrelid = bms_singleton_member(sjinfo->syn_righthand);

		/* We verify that exactly one JoinExpr gets removed */
		nremoved = 0;
		root->parse->jointree = (FromExpr *)
			remove_join_from_jointree((Node *) root->parse->jointree,
									  sjinfo->ojrelid, &nremoved);
		if (nremoved != 1)
			elog(ERROR, "failed to find join %d in jointree", sjinfo->ojrelid);

		/* Track all the relids we've removed, for use below */
		removed_relids = bms_add_member(removed_relids, innerrelid);
		removed_relids = bms_add_member(removed_relids, sjinfo->ojrelid);

		/*
		 * As in pull_up_simple_subquery, discard no-longer-needed subqueries.
		 * This is not just an optimization, but is necessary to prevent
		 * subsequent processing from descending into stale subtrees and
		 * seeing inconsistent data.  For the same reason, discard any
		 * tablesample and securityQuals subtrees of the removed rel.
		 * (Although simple_rte_array[] will be rebuilt shortly, we can still
		 * use it to find the RTE in the parse tree.)
		 */
		rte = root->simple_rte_array[innerrelid];
		if (rte->rtekind == RTE_SUBQUERY)
			rte->subquery = NULL;
		rte->tablesample = NULL;
		rte->securityQuals = NIL;

		/*
		 * It's okay to keep scanning join_info_list for more removable joins,
		 * even though the data that join_is_removable consults is now
		 * slightly out of date.  Removing a join can only delete attr_needed
		 * bits and join clauses, and any attr_needed bit or join clause that
		 * mentions the removed rel above its own join level would have
		 * prevented that rel from being removable.  So what remains to be
		 * examined is unchanged by what we just did.
		 *
		 * The converse doesn't hold: dropping a join can make some other join
		 * removable that didn't look so before.  That's why our caller loops
		 * until we report finding nothing more to remove.
		 */
	}
/* …（同文件无关代码省略）… */
static bool
join_is_removable(PlannerInfo *root, SpecialJoinInfo *sjinfo)
{
	int			innerrelid;
	RelOptInfo *innerrel;
	Relids		inputrelids;
	Relids		joinrelids;
	List	   *clause_list = NIL;
	ListCell   *l;
	int			attroff;

	/*
	 * Must be a left join to a single baserel, else we aren't going to be
	 * able to do anything with it.
	 */
	if (sjinfo->jointype != JOIN_LEFT)
		return false;

	/*
	 * We test the syntactic righthand side, not min_righthand, because the
	 * removal is done by deleting the whole righthand subtree of the join.
	 * (min_righthand can be a singleton when syn_righthand is not, but in
	 * such a case the attr_needed tests below would reject the join anyway.)
	 */
	if (!bms_get_singleton_member(sjinfo->syn_righthand, &innerrelid))
		return false;
	Assert(bms_equal(sjinfo->min_righthand, sjinfo->syn_righthand));

	/*
	 * Never try to eliminate a left join to the query result rel.  Although
	 * the case is syntactically impossible in standard SQL, MERGE will build
	 * a join tree that looks exactly like that.
	 */
	if (innerrelid == root->parse->resultRelation)
		return false;

	innerrel = find_base_rel(root, innerrelid);

	/*
	 * Before we go to the effort of checking whether any innerrel variables
	 * are needed above the join, make a quick check to eliminate cases in
	 * which we will surely be unable to prove uniqueness of the innerrel.
	 */
	if (!rel_supports_distinctness(root, innerrel))
		return false;

	/* Compute the relid set for the join we are considering */
	inputrelids = bms_union(sjinfo->min_lefthand, sjinfo->min_righthand);
	Assert(sjinfo->ojrelid != 0);
	joinrelids = bms_copy(inputrelids);
	joinrelids = bms_add_member(joinrelids, sjinfo->ojrelid);

	/*
	 * We can't remove the join if any inner-rel attributes are used above the
	 * join.  Here, "above" the join includes pushed-down conditions, so we
	 * should reject if attr_needed includes the OJ's own relid; therefore,
	 * compare to inputrelids not joinrelids.
	 *
	 * As a micro-optimization, it seems better to start with max_attr and
	 * count down rather than starting with min_attr and counting up, on the
	 * theory that the system attributes are somewhat less likely to be wanted
	 * and should be tested last.
	 */
	for (attroff = innerrel->max_attr - innerrel->min_attr;
		 attroff >= 0;
		 attroff--)
	{
		if (!bms_is_subset(innerrel->attr_needed[attroff], inputrelids))
			return false;
	}

	/*
	 * Similarly check that the inner rel isn't needed by any PlaceHolderVars
	 * that will be used above the join.  The PHV case is a little bit more
	 * complicated, because PHVs may have been assigned a ph_eval_at location
	 * that includes the innerrel, yet their contained expression might not
	 * actually reference the innerrel (it could be just a constant, for
	 * instance).  If such a PHV is due to be evaluated above the join then it
	 * needn't prevent join removal.
	 */
	foreach(l, root->placeholder_list)
	{
		PlaceHolderInfo *phinfo = (PlaceHolderInfo *) lfirst(l);

		if (bms_overlap(phinfo->ph_lateral, innerrel->relids))
			return false;		/* it references innerrel laterally */
		if (!bms_overlap(phinfo->ph_eval_at, innerrel->relids))
			continue;			/* it definitely doesn't reference innerrel */
		if (bms_is_subset(phinfo->ph_needed, inputrelids))
			continue;			/* PHV is not used above the join */
		if (!bms_is_member(sjinfo->ojrelid, phinfo->ph_eval_at))
			return false;		/* it has to be evaluated below the join */

		/*
		 * We need to be sure there will still be a place to evaluate the PHV
		 * if we remove the join, ie that ph_eval_at wouldn't become empty.
		 */
		if (!bms_overlap(sjinfo->min_lefthand, phinfo->ph_eval_at))
			return false;		/* there isn't any other place to eval PHV */
		/* Check contained expression last, since this is a bit expensive */
		if (bms_overlap(pull_varnos(root, (Node *) phinfo->ph_var->phexpr),
						innerrel->relids))
			return false;		/* contained expression references innerrel */
	}

	/*
	 * Search for mergejoinable clauses that constrain the inner rel against
	 * either the outer rel or a pseudoconstant.  If an operator is
	 * mergejoinable then it behaves like equality for some btree opclass, so
	 * it's what we want.  The mergejoinability test also eliminates clauses
	 * containing volatile functions, which we couldn't depend on.
	 */
	foreach(l, innerrel->joininfo)
	{
		RestrictInfo *restrictinfo = (RestrictInfo *) lfirst(l);

		/*
		 * If the current join commutes with some other outer join(s) via
		 * outer join identity 3, there will be multiple clones of its join
		 * clauses in the joininfo list.  We want to consider only the
		 * has_clone form of such clauses.  Processing more than one form
		 * would be wasteful, and also some of the others would confuse the
		 * RINFO_IS_PUSHED_DOWN test below.
		 */
		if (restrictinfo->is_clone)
			continue;			/* ignore it */

		/*
		 * If it's not a join clause for this outer join, we can't use it.
		 * Note that if the clause is pushed-down, then it is logically from
		 * above the outer join, even if it references no other rels (it might
		 * be from WHERE, for example).
		 */
		if (RINFO_IS_PUSHED_DOWN(restrictinfo, joinrelids))
			continue;			/* ignore; not useful here */

		/* Ignore if it's not a mergejoinable clause */
		if (!restrictinfo->can_join ||
			restrictinfo->mergeopfamilies == NIL)
			continue;			/* not mergejoinable */

		/*
		 * Check if the clause has the form "outer op inner" or "inner op
		 * outer", and if so mark which side is inner.
		 */
		if (!clause_sides_match_join(restrictinfo, sjinfo->min_lefthand,
									 innerrel->relids))
			continue;			/* no good for these input relations */

		/* OK, add to list */
		clause_list = lappend(clause_list, restrictinfo);
	}

	/*
	 * Now that we have the relevant equality join clauses, try to prove the
	 * innerrel distinct.
	 */
	if (rel_is_distinct_for(root, innerrel, clause_list, NULL))
		return true;

	/*
	 * Some day it would be nice to check for other methods of establishing
	 * distinctness.
	 */
	return false;
}
/* …（同文件无关代码省略）… */
static Node *
remove_join_from_jointree(Node *jtnode, int ojrelid, int *nremoved)
{
	if (jtnode == NULL)
		return NULL;
	if (IsA(jtnode, RangeTblRef))
	{
		/* nothing to do here */
	}
	else if (IsA(jtnode, FromExpr))
	{
		FromExpr   *f = (FromExpr *) jtnode;
		ListCell   *l;

		foreach(l, f->fromlist)
			lfirst(l) = remove_join_from_jointree((Node *) lfirst(l),
												  ojrelid, nremoved);
	}
	else if (IsA(jtnode, JoinExpr))
	{
		JoinExpr   *j = (JoinExpr *) jtnode;

		if (j->rtindex == ojrelid)
		{
			(*nremoved)++;
			return j->larg;
		}
		j->larg = remove_join_from_jointree(j->larg, ojrelid, nremoved);
		j->rarg = remove_join_from_jointree(j->rarg, ojrelid, nremoved);
	}
	else
		elog(ERROR, "unrecognized jointree node type: %d",
			 (int) nodeTag(jtnode));

	return jtnode;
}
/* …（同文件无关代码省略）… */
static bool
reduce_semijoin_in_jointree(Node *jtnode, Relids syn_righthand)
{
	if (jtnode == NULL)
		return false;
	if (IsA(jtnode, RangeTblRef))
	{
		/* nothing to do here */
	}
	else if (IsA(jtnode, FromExpr))
	{
		FromExpr   *f = (FromExpr *) jtnode;
		ListCell   *l;

		foreach(l, f->fromlist)
		{
			if (reduce_semijoin_in_jointree((Node *) lfirst(l), syn_righthand))
				return true;
		}
	}
	else if (IsA(jtnode, JoinExpr))
	{
		JoinExpr   *j = (JoinExpr *) jtnode;

		if (j->jointype == JOIN_SEMI &&
			bms_equal(get_relids_in_jointree(j->rarg, true, false),
					  syn_righthand))
		{
			j->jointype = JOIN_INNER;
			return true;
		}
		if (reduce_semijoin_in_jointree(j->larg, syn_righthand))
			return true;
		if (reduce_semijoin_in_jointree(j->rarg, syn_righthand))
			return true;
	}
	else
		elog(ERROR, "unrecognized jointree node type: %d",
			 (int) nodeTag(jtnode));

	return false;
}
/* …（同文件无关代码省略）… */
static bool
rel_supports_distinctness(PlannerInfo *root, RelOptInfo *rel)
{
	/* We only know about baserels ... */
	if (rel->reloptkind != RELOPT_BASEREL)
		return false;
	if (rel->rtekind == RTE_RELATION)
	{
		/*
		 * For a plain relation, we only know how to prove uniqueness by
		 * reference to unique indexes.  Make sure there's at least one
		 * suitable unique index.  It must be immediately enforced, and not a
		 * partial index. (Keep these conditions in sync with
		 * relation_has_unique_index_for!)
		 */
		ListCell   *lc;

		foreach(lc, rel->indexlist)
		{
			IndexOptInfo *ind = (IndexOptInfo *) lfirst(lc);

			if (ind->unique && ind->immediate && ind->indpred == NIL)
				return true;
		}
	}
	else if (rel->rtekind == RTE_SUBQUERY)
	{
		Query	   *subquery = root->simple_rte_array[rel->relid]->subquery;

		/* Check if the subquery has any qualities that support distinctness */
		if (query_supports_distinctness(subquery))
			return true;
	}
	/* We have no proof rules for any other rtekinds. */
	return false;
}
/* …（同文件无关代码省略）… */
 * Note that the passed-in clause_list may be destructively modified!  This
 * is OK for current uses, because the clause_list is built by the caller for
 * the sole purpose of passing to this function.
 *
 * (*extra_clauses) to be set to the right sides of baserestrictinfo clauses,
 * looking like "x = const" if distinctness is derived from such clauses, not
 * joininfo clauses.  Pass NULL to the extra_clauses if this value is not
 * needed.
 */
static bool
rel_is_distinct_for(PlannerInfo *root, RelOptInfo *rel, List *clause_list,
					List **extra_clauses)
{
	/*
	 * We could skip a couple of tests here if we assume all callers checked
/* …（同文件无关代码省略）… */
	{
		/*
		 * Examine the indexes to see if we have a matching unique index.
		 * relation_has_unique_index_for automatically adds any usable
		 * restriction clauses for the rel, so we needn't do that here.
		 */
		if (relation_has_unique_index_for(root, rel, clause_list, extra_clauses))
			return true;
	}
	else if (rel->rtekind == RTE_SUBQUERY)
/* …（同文件无关代码省略）… */
bool
query_supports_distinctness(Query *query)
{
	/* SRFs break distinctness except with plain DISTINCT, see below */
	if (query->hasTargetSRFs &&
		(query->distinctClause == NIL || query->hasDistinctOn))
		return false;

	/* check for features we can prove distinctness with */
	if (query->distinctClause != NIL ||
		query->groupClause != NIL ||
		query->groupingSets != NIL ||
		query->hasAggs ||
		query->havingQual ||
		query->setOperations)
		return true;

	return false;
}
/* …（同文件无关代码省略）… */
static DistinctColInfo *
distinct_col_search(int colno, List *distinct_cols)
{
	foreach_ptr(DistinctColInfo, dcinfo, distinct_cols)
	{
		if (dcinfo->colno == colno)
			return dcinfo;
	}

	return NULL;
}
/* …（同文件无关代码省略）… */
				   JoinType jointype,
				   List *restrictlist,
				   bool force_cache)
{
	return innerrel_is_unique_ext(root, joinrelids, outerrelids, innerrel,
								  jointype, restrictlist, force_cache, NULL);
}

/*
 * innerrel_is_unique_ext
 *	  Do the same as innerrel_is_unique(), but also set to (*extra_clauses)
 *	  additional clauses from a baserestrictinfo list used to prove the
 *	  uniqueness.
 *
 * A non-NULL extra_clauses indicates that we're checking for self-join and
 * correspondingly dealing with filtered clauses.
 */
static bool
innerrel_is_unique_ext(PlannerInfo *root,
					   Relids joinrelids,
					   Relids outerrelids,
					   RelOptInfo *innerrel,
					   JoinType jointype,
					   List *restrictlist,
					   bool force_cache,
					   List **extra_clauses)
{
	MemoryContext old_context;
	ListCell   *lc;
	UniqueRelInfo *uniqueRelInfo;
	List	   *outer_exprs = NIL;
	bool		self_join = (extra_clauses != NULL);

	/* Certainly can't prove uniqueness when there are no joinclauses */
	if (restrictlist == NIL)
/* …（同文件无关代码省略）… */

	/*
	 * Query the cache to see if we've managed to prove that innerrel is
	 * unique for any subset of this outerrel.  For non-self-join search, we
	 * don't need an exact match, as extra outerrels can't make the innerrel
	 * any less unique (or more formally, the restrictlist for a join to a
	 * superset outerrel must be a superset of the conditions we successfully
	 * used before). For self-join search, we require an exact match of
	 * outerrels because we need extra clauses to be valid for our case. Also,
	 * for self-join checking we've filtered the clauses list.  Thus, we can
	 * match only the result cached for a self-join search for another
	 * self-join check.
	 */
	foreach(lc, innerrel->unique_for_rels)
	{
		uniqueRelInfo = (UniqueRelInfo *) lfirst(lc);

		if ((!self_join && bms_is_subset(uniqueRelInfo->outerrelids, outerrelids)) ||
			(self_join && bms_equal(uniqueRelInfo->outerrelids, outerrelids) &&
			 uniqueRelInfo->self_join))
		{
			if (extra_clauses)
				*extra_clauses = uniqueRelInfo->extra_clauses;
			return true;		/* Success! */
		}
	}

	/*
/* …（同文件无关代码省略）… */

	/* No cached information, so try to make the proof. */
	if (is_innerrel_unique_for(root, joinrelids, outerrelids, innerrel,
							   jointype, restrictlist,
							   self_join ? &outer_exprs : NULL))
	{
		/*
		 * Cache the positive result for future probes, being sure to keep it
/* …（同文件无关代码省略）… */
		 * supersets of them anyway.
		 */
		old_context = MemoryContextSwitchTo(root->planner_cxt);
		uniqueRelInfo = makeNode(UniqueRelInfo);
		uniqueRelInfo->outerrelids = bms_copy(outerrelids);
		uniqueRelInfo->self_join = self_join;
		uniqueRelInfo->extra_clauses = outer_exprs;
		innerrel->unique_for_rels = lappend(innerrel->unique_for_rels,
											uniqueRelInfo);
		MemoryContextSwitchTo(old_context);

		if (extra_clauses)
			*extra_clauses = outer_exprs;
		return true;			/* Success! */
	}
	else
/* …（同文件无关代码省略）… */
static bool
is_innerrel_unique_for(PlannerInfo *root,
					   Relids joinrelids,
					   Relids outerrelids,
					   RelOptInfo *innerrel,
					   JoinType jointype,
					   List *restrictlist,
					   List **extra_clauses)
{
	List	   *clause_list = NIL;
	ListCell   *lc;

	/*
	 * Search for mergejoinable clauses that constrain the inner rel against
	 * the outer rel.  If an operator is mergejoinable then it behaves like
	 * equality for some btree opclass, so it's what we want.  The
	 * mergejoinability test also eliminates clauses containing volatile
	 * functions, which we couldn't depend on.
	 */
	foreach(lc, restrictlist)
	{
		RestrictInfo *restrictinfo = (RestrictInfo *) lfirst(lc);

		/*
		 * As noted above, if it's a pushed-down clause and we're at an outer
		 * join, we can't use it.
		 */
		if (IS_OUTER_JOIN(jointype) &&
			RINFO_IS_PUSHED_DOWN(restrictinfo, joinrelids))
			continue;

		/* Ignore if it's not a mergejoinable clause */
		if (!restrictinfo->can_join ||
			restrictinfo->mergeopfamilies == NIL)
			continue;			/* not mergejoinable */

		/*
		 * Check if the clause has the form "outer op inner" or "inner op
		 * outer", and if so mark which side is inner.
		 */
		if (!clause_sides_match_join(restrictinfo, outerrelids,
									 innerrel->relids))
			continue;			/* no good for these input relations */

		/* OK, add to the list */
		clause_list = lappend(clause_list, restrictinfo);
	}

	/* Let rel_is_distinct_for() do the hard work */
	return rel_is_distinct_for(root, innerrel, clause_list, extra_clauses);
}

/*
/* …（同文件无关代码省略）… */
static Node *
remove_rel_from_jointree(Node *jtnode, int relid,
						 Node **orphan_quals, int *nremoved)
{
	if (jtnode == NULL)
		return NULL;
	if (IsA(jtnode, RangeTblRef))
	{
		RangeTblRef *rtr = (RangeTblRef *) jtnode;

		if (rtr->rtindex == relid)
		{
			(*nremoved)++;
			return NULL;
		}
	}
	else if (IsA(jtnode, FromExpr))
	{
		FromExpr   *f = (FromExpr *) jtnode;
		List	   *newfromlist = NIL;
		Node	   *sub_orphans = NULL;
		ListCell   *l;

		foreach(l, f->fromlist)
		{
			Node	   *newchild;

			newchild = remove_rel_from_jointree((Node *) lfirst(l), relid,
												&sub_orphans, nremoved);
			if (newchild != NULL)
				newfromlist = lappend(newfromlist, newchild);
		}
		f->fromlist = newfromlist;
		f->quals = merge_quals(sub_orphans, f->quals);
		if (newfromlist == NIL)
		{
			/* Nothing left here, so pass our quals up to the parent */
			*orphan_quals = merge_quals(f->quals, *orphan_quals);
			return NULL;
		}
	}
	else if (IsA(jtnode, JoinExpr))
	{
		JoinExpr   *j = (JoinExpr *) jtnode;
		Node	   *sub_orphans = NULL;

		j->larg = remove_rel_from_jointree(j->larg, relid,
										   &sub_orphans, nremoved);
		j->rarg = remove_rel_from_jointree(j->rarg, relid,
										   &sub_orphans, nremoved);
		if (j->larg == NULL || j->rarg == NULL)
		{
			Node	   *surviving = (j->larg != NULL) ? j->larg : j->rarg;
			Node	   *quals = merge_quals(sub_orphans, j->quals);

			/* As explained above, this can only happen for an inner join */
			Assert(j->jointype == JOIN_INNER);
			/* We can't have removed both children */
			Assert(surviving != NULL);

			/*
			 * Replace the join by a FromExpr, so that the surviving side's
			 * rows are still filtered by the join's conditions.
			 */
			return (Node *) makeFromExpr(list_make1(surviving), quals);
		}
		/* A subtree that survives never hands any quals back to us */
		Assert(sub_orphans == NULL);
	}
	else
		elog(ERROR, "unrecognized jointree node type: %d",
			 (int) nodeTag(jtnode));

	return jtnode;
}
/* …（同文件无关代码省略）… */
static Node *
merge_quals(Node *quals1, Node *quals2)
{
	if (quals1 == NULL)
		return quals2;
	if (quals2 == NULL)
		return quals1;
	return (Node *) list_concat(castNode(List, quals1),
								castNode(List, quals2));
}
/* …（同文件无关代码省略）… */
}

/*
 * split_selfjoin_quals
 *		Processes 'joinquals' by building two lists: one containing the quals
 *		where the columns/exprs are on either side of the join match and
 *		another one containing the remaining quals.
 *
 * 'joinquals' must only contain quals for a RTE_RELATION being joined to
 * itself.
 */
static void
split_selfjoin_quals(List *joinquals, List **selfjoinquals,
					 List **otherjoinquals)
{
	List	   *sjoinquals = NIL;
	List	   *ojoinquals = NIL;

	foreach_node(RestrictInfo, rinfo, joinquals)
	{
/* …（同文件无关代码省略）… */
		 * Since the given joinquals all came from
		 * generate_join_implied_equalities, they ought to look like equality
		 * operators on single-relation expressions.  But let's check that.
		 * Anything that doesn't look like that can be dumped into ojoinquals.
		 */
		if (!rinfo->mergeopfamilies ||
			bms_num_members(rinfo->clause_relids) != 2 ||
			bms_membership(rinfo->left_relids) != BMS_SINGLETON ||
			bms_membership(rinfo->right_relids) != BMS_SINGLETON)
		{
			ojoinquals = lappend(ojoinquals, rinfo);
			continue;
		}

		expr = (OpExpr *) rinfo->clause;

		if (!IsA(expr, OpExpr) || list_length(expr->args) != 2)
		{
			ojoinquals = lappend(ojoinquals, rinfo);
			continue;
		}

		leftexpr = get_leftop(rinfo->clause);
		rightexpr = copyObject(get_rightop(rinfo->clause));
/* …（同文件无关代码省略）… */
					   bms_singleton_member(rinfo->left_relids), 0);

		if (equal(leftexpr, rightexpr))
			sjoinquals = lappend(sjoinquals, rinfo);
		else
			ojoinquals = lappend(ojoinquals, rinfo);
	}

	*selfjoinquals = sjoinquals;
	*otherjoinquals = ojoinquals;
}

/*
 * Check that each base restriction used to prove uniqueness of relid has
 * a matching restriction in outer->baserestrictinfo, after replacing
 * relid with outer->relid.
 *
 * Require equal() clauses, including the operator and input collation.
 * Formerly this tried to match commuted forms of clauses, but that added
 * a great deal of extra complication without much extra value.
 */
static bool
match_unique_clauses(RelOptInfo *outer, List *uclauses, Index relid)
{
	Assert(outer->relid > 0 && relid > 0);

	foreach_node(RestrictInfo, rinfo, uclauses)
	{
		Expr	   *clause;
		bool		matched = false;

		/* Convert the clause from uclauses to use outer's Vars */
		clause = (Expr *) copyObject(rinfo->clause);
		ChangeVarNodes((Node *) clause, relid, outer->relid, 0);

		/* Look for a matching restriction on the outer relation */
		foreach_node(RestrictInfo, orinfo, outer->baserestrictinfo)
		{
			if (equal(clause, orinfo->clause))
			{
				matched = true;
				break;
			}
		}

		if (!matched)
			return false;
	}

	return true;
}

/*
/* …（同文件无关代码省略）… */
	int			k;				/* Index of kept relation */
	int			r = -1;			/* Index of removed relation */

	while ((r = bms_next_member(relids, r)) > 0)
	{
		RelOptInfo *rrel = root->simple_rel_array[r];
/* …（同文件无关代码省略）… */
			RelOptInfo *krel = root->simple_rel_array[k];
			List	   *restrictlist;
			List	   *selfjoinquals;
			List	   *otherjoinquals;
			ListCell   *lc;
			bool		jinfo_check = true;
			PlanRowMark *kmark = NULL;
			PlanRowMark *rmark = NULL;
			List	   *uclauses = NIL;

			/* A sanity check: the relations have the same Oid. */
			Assert(root->simple_rte_array[k]->relid ==
/* …（同文件无关代码省略）… */
			restrictlist = generate_join_implied_equalities(root, joinrelids,
															rrel->relids,
															krel, NULL);
			if (restrictlist == NIL)
				continue;

			/*
			 * Process restrictlist to separate the self-join quals from the
			 * other quals. e.g., "x = x" goes to selfjoinquals and "a = b" to
			 * otherjoinquals.
			 */
			split_selfjoin_quals(restrictlist, &selfjoinquals, &otherjoinquals);

			Assert(list_length(restrictlist) ==
				   (list_length(selfjoinquals) + list_length(otherjoinquals)));

			/*
			 * To enable SJE for the only degenerate case without any self
			 * join clauses at all, add baserestrictinfo to this list. The
			 * degenerate case works only if both sides have the same clause.
			 * So doesn't matter which side to add.
			 */
			selfjoinquals = list_concat(selfjoinquals, krel->baserestrictinfo);

			/*
			 * Determine if the rrel can duplicate outer rows. We must bypass
			 * the unique rel cache here since we're possibly using a subset
			 * of join quals. We can use 'force_cache' == true when all join
			 * quals are self-join quals.  Otherwise, we could end up putting
			 * false negatives in the cache.
			 */
			if (!innerrel_is_unique_ext(root, joinrelids, rrel->relids,
										krel, JOIN_INNER, selfjoinquals,
										list_length(otherjoinquals) == 0,
										&uclauses))
				continue;

			/*
			 * 'uclauses' is the copy of outer->baserestrictinfo that are
			 * associated with an index.  We proved by matching selfjoinquals
			 * to a unique index that the outer relation has at most one
			 * matching row for each inner row.  Sometimes that is not enough.
			 * e.g. "WHERE s1.b = s2.b AND s1.a = 1 AND s2.a = 2" when the
			 * unique index is (a,b).  Having non-empty uclauses, we must
			 * validate that the inner baserestrictinfo contains the same
			 * expressions, or we won't match the same row on each side of the
			 * join.
			 */
			if (!match_unique_clauses(rrel, uclauses, krel->relid))
				continue;

			/* OK, remove rrel from the query */
