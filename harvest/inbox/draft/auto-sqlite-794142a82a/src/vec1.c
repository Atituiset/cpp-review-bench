// AUTO-DRAFT from sqlite/sqlite PR #b5cfd9aae8ea50bfb1a31b9171f06379220bb9f2
typedef struct Vec1TrainCtx Vec1TrainCtx;
/* …（同文件无关代码省略）… */
  // <<< BUG ANCHOR
static void vec1TrainPrepareLog(Vec1TrainCtx *p){
  if( p->zLogFunction ){
    char *zSql = sqlite3_mprintf("SELECT %s(?, ?)", p->zLogFunction);
    if( zSql==0 ){
      sqlite3_result_error_nomem(p->pCtx);
      p->rc = SQLITE_NOMEM;
