// AUTO-DRAFT from sqlite/sqlite PR #106755d1166e88aeb9bb2e97647514871af46204
typedef struct Fts5Cursor Fts5Cursor;
typedef struct Fts5FullTable Fts5FullTable;
/* …（同文件无关代码省略）… */
#define FTS5CSR_REQUIRE_RESEEK    0x20
/* …（同文件无关代码省略）… */
#define CsrFlagSet(pCsr, flag)   ((pCsr)->csrflags |= (flag))
/* …（同文件无关代码省略）… */
#define FTS5_PLAN_MATCH          1       /* (<tbl> MATCH ?) */
/* …（同文件无关代码省略）… */
  // <<< BUG ANCHOR

/*
** Set the FTS5CSR_REQUIRE_RESEEK flag on all FTS5_PLAN_MATCH cursors 
** open on table pTab.
*/
static void fts5TripCursors(Fts5FullTable *pTab){
  Fts5Cursor *pCsr;
  for(pCsr=pTab->pGlobal->pCsr; pCsr; pCsr=pCsr->pNext){
    if( pCsr->ePlan==FTS5_PLAN_MATCH
     && pCsr->base.pVtab==(sqlite3_vtab*)pTab 
    ){
      CsrFlagSet(pCsr, FTS5CSR_REQUIRE_RESEEK);
