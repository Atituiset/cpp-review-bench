// AUTO-DRAFT from postgres/postgres PR #9774003d95385e129e5f2b31c28d7bfe96a76b16
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
typedef Bitmapset *Relids;
/* …（同文件无关代码省略）… */
 * populate these fields, for base rels; but someday they might be used for
 * join rels too:
 *
 *		unique_for_rels - list of UniqueRelInfo, each one being a set of other
 *					rels for which this one has been proven unique
 *		non_unique_for_rels - list of Relid sets, each one being a set of
 *					other rels for which we have tried and failed to prove
/* …（同文件无关代码省略）… */
	/*
	 * cache space for remembering if we have proven this relation unique
	 */
	/* known unique for these other relid set(s) given in UniqueRelInfo(s) */
	List	   *unique_for_rels;
	/* known not unique for these set(s) */
	List	   *non_unique_for_rels;
/* …（同文件无关代码省略）… */
typedef struct AggTransInfo
{
	pg_node_attr(no_copy_equal, no_read, no_query_jumble)

	NodeTag		type;

	/* Inputs for this transition state */
	List	   *args;
	Expr	   *aggfilter;

	/* Oid of the state transition function */
	Oid			transfn_oid;

	/* Oid of the serialization function, or InvalidOid if none */
	Oid			serialfn_oid;

	/* Oid of the deserialization function, or InvalidOid if none */
	Oid			deserialfn_oid;

	/* Oid of the combine function, or InvalidOid if none */
	Oid			combinefn_oid;

	/* Oid of state value's datatype */
	Oid			aggtranstype;

	/* Additional data about transtype */
	int32		aggtranstypmod;
	int			transtypeLen;
	bool		transtypeByVal;

	/* Space-consumption estimate */
	int32		aggtransspace;

	/* Initial value from pg_aggregate entry */
	Datum		initValue pg_node_attr(read_write_ignore);
	bool		initValueIsNull;
} AggTransInfo;

/*
 * UniqueRelInfo caches a fact that a relation is unique when being joined
 * to other relation(s).
 */
typedef struct UniqueRelInfo
{
	pg_node_attr(no_copy_equal, no_read, no_query_jumble)

	NodeTag		type;

	/*
	 * The relation in consideration is unique when being joined with this set
	 * of other relation(s).
	 */
	Relids		outerrelids;

	/*
	 * The relation in consideration is unique when considering only clauses
	 * suitable for self-join (passed split_selfjoin_quals()).
	 */
	bool		self_join;

	/*
	 * Additional clauses from a baserestrictinfo list that were used to prove
	 * the uniqueness.   We cache it for the self-join checking procedure: a
	 * self-join can be removed if the outer relation contains strictly the
	 * same set of clauses.
	 */
	List	   *extra_clauses;
} UniqueRelInfo;

#endif							/* PATHNODES_H */
