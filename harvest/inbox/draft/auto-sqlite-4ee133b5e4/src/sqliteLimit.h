// AUTO-DRAFT from sqlite/sqlite PR #5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2
**         c17 AS (SELECT a.x AS x FROM c16 a, c16 b)
**    SELECT count(*) FROM c17;
**
** See Bug 2026-10-04T05:35:14Z
*/
#ifndef SQLITE_MAX_CTES
# define SQLITE_MAX_CTES 50000
#endif

/*
