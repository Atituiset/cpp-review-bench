// AUTO-DRAFT from postgres/postgres PR #9b0d1a3539796582fd97b0855bb9afce5b0ad97d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
	PG_RETURN_POINTER(entry);
}

/* GiST query consistency check for multiranges */
Datum
multirange_gist_consistent(PG_FUNCTION_ARGS)
/* …（同文件无关代码省略）… */
	if (GIST_LEAF(entry))
	{
		if (!OidIsValid(subtype) || subtype == ANYMULTIRANGEOID)
			result = range_gist_consistent_leaf_multirange(typcache, strategy, key,
														   DatumGetMultirangeTypeP(query));
		else if (subtype == ANYRANGEOID)
			result = range_gist_consistent_leaf_range(typcache, strategy, key,
													  DatumGetRangeTypeP(query));
/* …（同文件无关代码省略）… */
static bool
multirange_union_range_equal(TypeCacheEntry *typcache,
							 const RangeType *r,
							 const MultirangeType *mr)
{
	RangeBound	lower1,
				upper1,
				lower2,
				upper2,
				tmp;
	bool		empty;

	if (RangeIsEmpty(r) || MultirangeIsEmpty(mr))
		return (RangeIsEmpty(r) && MultirangeIsEmpty(mr));

	range_deserialize(typcache, r, &lower1, &upper1, &empty);
	Assert(!empty);
	multirange_get_bounds(typcache, mr, 0, &lower2, &tmp);
	multirange_get_bounds(typcache, mr, mr->rangeCount - 1, &tmp, &upper2);

	return (range_cmp_bounds(typcache, &lower1, &lower2) == 0 &&
			range_cmp_bounds(typcache, &upper1, &upper2) == 0);
}
/* …（同文件无关代码省略）… */
static bool
range_gist_consistent_leaf_range(TypeCacheEntry *typcache,
								 StrategyNumber strategy,
								 const RangeType *key,
								 const RangeType *query)
{
	switch (strategy)
	{
		case RANGESTRAT_BEFORE:
			return range_before_internal(typcache, key, query);
		case RANGESTRAT_OVERLEFT:
			return range_overleft_internal(typcache, key, query);
		case RANGESTRAT_OVERLAPS:
			return range_overlaps_internal(typcache, key, query);
		case RANGESTRAT_OVERRIGHT:
			return range_overright_internal(typcache, key, query);
		case RANGESTRAT_AFTER:
			return range_after_internal(typcache, key, query);
		case RANGESTRAT_ADJACENT:
			return range_adjacent_internal(typcache, key, query);
		case RANGESTRAT_CONTAINS:
			return range_contains_internal(typcache, key, query);
		case RANGESTRAT_CONTAINED_BY:
			return range_contained_by_internal(typcache, key, query);
		case RANGESTRAT_EQ:
			return range_eq_internal(typcache, key, query);
		default:
			elog(ERROR, "unrecognized range strategy: %d", strategy);
			return false;		/* keep compiler quiet */
	}
}
/* …（同文件无关代码省略）… */
static bool
range_gist_consistent_leaf_multirange(TypeCacheEntry *typcache,
									  StrategyNumber strategy,
									  const RangeType *key,
									  const MultirangeType *query)
{
	switch (strategy)
	{
		case RANGESTRAT_BEFORE:
			return range_before_multirange_internal(typcache, key, query);
		case RANGESTRAT_OVERLEFT:
			return range_overleft_multirange_internal(typcache, key, query);
		case RANGESTRAT_OVERLAPS:
			return range_overlaps_multirange_internal(typcache, key, query);
		case RANGESTRAT_OVERRIGHT:
			return range_overright_multirange_internal(typcache, key, query);
		case RANGESTRAT_AFTER:
			return range_after_multirange_internal(typcache, key, query);
		case RANGESTRAT_ADJACENT:
			return range_adjacent_multirange_internal(typcache, key, query);
		case RANGESTRAT_CONTAINS:
			return range_contains_multirange_internal(typcache, key, query);
		case RANGESTRAT_CONTAINED_BY:
			return multirange_contains_range_internal(typcache, query, key);
		case RANGESTRAT_EQ:
			return multirange_union_range_equal(typcache, key, query);
		default:
			elog(ERROR, "unrecognized range strategy: %d", strategy);
			return false;		/* keep compiler quiet */
	}
}
