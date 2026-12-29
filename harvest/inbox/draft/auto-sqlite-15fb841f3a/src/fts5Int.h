// AUTO-DRAFT from sqlite/sqlite PR #932afe8238c0ff7c665c6ec16d75119a6b361a18
typedef sqlite3_int64 i64;
/* …（同文件无关代码省略）… */
typedef struct Fts5Global Fts5Global;
/* …（同文件无关代码省略）… */
typedef struct Fts5Config Fts5Config;
/* …（同文件无关代码省略）… */
typedef struct Fts5Table Fts5Table;
/* …（同文件无关代码省略）… */
  // <<< BUG ANCHOR
int sqlite3Fts5LoadTokenizer(Fts5Config *pConfig);

Fts5Table *sqlite3Fts5TableFromCsrid(Fts5Global*, i64);

int sqlite3Fts5FlushToDisk(Fts5Table*);
