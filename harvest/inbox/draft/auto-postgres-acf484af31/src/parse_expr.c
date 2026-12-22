// AUTO-DRAFT from postgres/postgres PR #dee477fc3c25975d5d72206abcfbf2152ff8dc29
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
	else
	{
		RowExpr    *rowexpr;

		/*
		 * We want only the columns listed in p_names->colnames, and we should
		 * use those names not whatever possibly-aliased names are in the RTE.
		 * We needn't worry about marking the RTE for SELECT access, as the
		 * common columns are surely so marked already.
		 */
		rowexpr = makeNode(RowExpr);
		rowexpr->args = expandNSItemVars(pstate, nsitem, sublevels_up,
										 location, NULL);
		rowexpr->row_typeid = RECORDOID;
		rowexpr->row_format = COERCE_IMPLICIT_CAST;
		rowexpr->colnames = copyObject(nsitem->p_names->colnames);
