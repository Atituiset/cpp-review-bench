// AUTO-DRAFT from sqlite/sqlite PR #11f44a0016f71cb7c1080778626596e790455886
#define DBPAGE_COLUMN_SCHEMA  2
/* …（同文件无关代码省略）… */
  */
  for(i=0; i<pIdxInfo->nConstraint; i++){
    struct sqlite3_index_constraint *p = &pIdxInfo->aConstraint[i];
    if( p->iColumn!=DBPAGE_COLUMN_SCHEMA ) continue;
    if( p->op!=SQLITE_INDEX_CONSTRAINT_EQ ) continue;
    if( !p->usable ){
      /* No solution. */
      return SQLITE_CONSTRAINT;
