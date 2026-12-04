// AUTO-DRAFT from sqlite/sqlite PR #bdb1d84eef6e21c4c736c1ef3138b843a267b234
#define BINFO_COLUMN_SCHEMA      10
/* …（同文件无关代码省略）… */
  int nCell;
  int iCell;
  // <<< BUG ANCHOR
  rc = sqlite3_prepare_v2(db, 
           "SELECT data FROM sqlite_dbpage('main') WHERE pgno=?1", -1,
           &pStmt, 0);
  if( rc ) return rc;
  pCsr->depth = 1;
  while(1){
    sqlite3_bind_int(pStmt, 1, pgno);
/* …（同文件无关代码省略）… */
      sqlite3_result_int(ctx, pCsr->depth);
      break;
    }
    case BINFO_COLUMN_SCHEMA: {
      sqlite3_result_text(ctx, pCsr->zSchema, -1, SQLITE_STATIC);
      break;
