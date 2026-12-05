// AUTO-DRAFT from sqlite/sqlite PR #04f07f095c21a92bda6308bc5fc9970150f67c13
  if( rc!=SQLITE_OK ){
    sqlite3_result_error(context, zErr, -1);
    sqlite3_free(zErr);
  }else if( x.zSep==0 ){
    sqlite3_result_error_nomem(context);
    sqlite3_free(x.z);
