// AUTO-DRAFT from sqlite/sqlite PR #befc4fb04c5e682377a6dd0c14ee6fdd5e955812
extern int sqlite3_sha_init(sqlite3*,char**,void*);
extern int sqlite3_stmtrand_init(sqlite3*,char**,void*);
extern int sqlite3_strdup_init(sqlite3*,char**,void*);

/*
** Print an error message and quit.
/* …（同文件无关代码省略）… */
  sqlite3_sha_init(cx.db, 0, 0);
  sqlite3_stmtrand_init(cx.db, 0, 0);
  sqlite3_strdup_init(cx.db, 0, 0);

  /* Add support for sqlite_dbdata and sqlite_dbptr virtual tables used
  ** by the recovery API */
