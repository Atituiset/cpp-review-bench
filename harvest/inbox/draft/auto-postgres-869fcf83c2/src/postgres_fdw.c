// AUTO-DRAFT from postgres/postgres PR #b8868ea57ed879201964ff112549d5ac9becef36
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
#include "executor/instrument.h"
#include "foreign/fdwapi.h"
#include "funcapi.h"
#include "miscadmin.h"
#include "nodes/makefuncs.h"
#include "nodes/nodeFuncs.h"
/* …（同文件无关代码省略）… */
typedef struct
{
	AttrNumber	local_attnum;	/* attribute number of local column */
	char	   *local_attname;	/* attribute name of local column */
	char	   *remote_attname; /* attribute name of remote column */
	int			res_index;		/* index of row in attribute stats result */
} RemoteAttributeMapping;
/* …（同文件无关代码省略）… */
												int *p_attrcnt, StringInfo column_list);
static void free_remattrmap(RemoteAttributeMapping *map, int len);
static bool attname_in_list(const char *attname, List *va_cols);
static int	remattrmap_cmp(const void *v1, const void *v2);
static bool match_attrmap(PGresult *res,
						  const char *local_schemaname,
/* …（同文件无关代码省略）… */
		/* Try to get attribute stats if needed. */
		if (attrcnt > 0)
		{
			/*
			 * The fetch_attstats query sends COLLATE "C" to the remote
			 * server; if it hasn't got it, fallback to sampling.
/* …（同文件无关代码省略）… */
				goto fetch_cleanup;
			}

			/* Fetch attribute stats. */
			remstats->att = attstats = fetch_attstats(conn,
													  server_version_num,
/* …（同文件无关代码省略）… */
static PGresult *
fetch_attstats(PGconn *conn, int server_version_num,
			   const char *remote_schemaname, const char *remote_relname,
			   const char *column_list)
{
	StringInfoData sql;
	PGresult   *res;

	/*
	 * The caller guarantees the remote server is v9.1, which supported
	 * COLLATE "C", or later
	 */
	Assert(server_version_num >= 90100);

	initStringInfo(&sql);

	/* Type name is collatable since Postgres 12 */
	if (server_version_num >= 120000)
		appendStringInfoString(&sql,
							   "SELECT DISTINCT ON (attname COLLATE \"C\") attname,");
	else
		appendStringInfoString(&sql,
							   "SELECT DISTINCT ON (attname::text COLLATE \"C\") attname,");

	appendStringInfoString(&sql,
						   " null_frac,"
						   " avg_width,"
						   " n_distinct,"
						   " most_common_vals,"
						   " most_common_freqs,"
						   " histogram_bounds,"
						   " correlation,");

	/* Elements stats are supported since Postgres 9.2 */
	if (server_version_num >= 90200)
		appendStringInfoString(&sql,
							   " most_common_elems,"
							   " most_common_elem_freqs,"
							   " elem_count_histogram,");
	else
		appendStringInfoString(&sql,
							   " NULL, NULL, NULL,");

	/* Range stats are supported since Postgres 17 */
	if (server_version_num >= 170000)
		appendStringInfoString(&sql,
							   " range_length_histogram,"
							   " range_empty_frac,"
							   " range_bounds_histogram");
	else
		appendStringInfoString(&sql,
							   " NULL, NULL, NULL");

	appendStringInfoString(&sql,
						   " FROM pg_catalog.pg_stats"
						   " WHERE schemaname = ");
	deparseStringLiteral(&sql, remote_schemaname);
	appendStringInfoString(&sql,
						   " AND tablename = ");
	deparseStringLiteral(&sql, remote_relname);
	appendStringInfo(&sql,
					 " AND attname = ANY(%s)",
					 column_list);

	/*
	 * Type name is collatable since Postgres 12  (inherited is supported
	 * since Postgres 9.0)
	 */
	if (server_version_num >= 120000)
		appendStringInfoString(&sql,
							   " ORDER BY attname COLLATE \"C\", inherited DESC");
	else
		appendStringInfoString(&sql,
							   " ORDER BY attname::text COLLATE \"C\", inherited DESC");

	res = pgfdw_exec_query(conn, sql.data, NULL);
	if (PQresultStatus(res) != PGRES_TUPLES_OK)
		pgfdw_report_error(res, conn, sql.data);

	if (PQnfields(res) != ATTSTATS_NUM_FIELDS)
		elog(ERROR, "unexpected result from fetch_attstats query");

	return res;
}
/* …（同文件无关代码省略）… */
	}
	appendStringInfoChar(column_list, ']');

	/* Sort the mappings by remote_attname if needed. */
	if (attrcnt > 1)
		qsort(remattrmap, attrcnt, sizeof(RemoteAttributeMapping), remattrmap_cmp);

	*p_attrcnt = attrcnt;
	return remattrmap;
}
/* …（同文件无关代码省略）… */
static void
free_remattrmap(RemoteAttributeMapping *map, int len)
{
	if (!map)
		return;

	for (int i = 0; i < len; i++)
	{
		Assert(map[i].local_attname);
		pfree(map[i].local_attname);
		Assert(map[i].remote_attname);
		pfree(map[i].remote_attname);
	}

	pfree(map);
}
/* …（同文件无关代码省略）… */
static bool
attname_in_list(const char *attname, List *va_cols)
{
	ListCell   *lc;

	if (va_cols == NIL)
		return true;

	foreach(lc, va_cols)
	{
		char	   *col = strVal(lfirst(lc));

		if (strcmp(attname, col) == 0)
			return true;
	}
	return false;
}

/*
 * Compare two RemoteAttributeMappings for sorting.
 */
static int
remattrmap_cmp(const void *v1, const void *v2)
{
	const RemoteAttributeMapping *r1 = v1;
	const RemoteAttributeMapping *r2 = v2;

	return strcmp(r1->remote_attname, r2->remote_attname);
}
