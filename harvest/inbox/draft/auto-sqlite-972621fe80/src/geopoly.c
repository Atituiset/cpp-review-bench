// AUTO-DRAFT from sqlite/sqlite PR #b44d57ea37f05198c04fd7edf3cabaebe6cb91b4
  if( i<=pRtree->nAux ){
    if( !pCsr->bAuxValid ){
      if( pCsr->pReadAux==0 ){
        rc = sqlite3_prepare_v3(pRtree->db, pRtree->zReadAuxSql, -1, 0,  // <<< BUG ANCHOR
                                &pCsr->pReadAux, 0);
        if( rc ) return rc;
      }
      sqlite3_bind_int64(pCsr->pReadAux, 1, 
/* …（同文件无关代码省略）… */
      ** is needed for the bounding box of the new r-tree entry and for the
      ** %_rowid record of the new rowid. */
      sqlite3_stmt *pRead = 0;
      rc = sqlite3_prepare_v3(pRtree->db, pRtree->zReadAuxSql, -1, 0,
                              &pRead, 0);
      if( rc==SQLITE_OK ){
        int rc2;
        sqlite3_bind_int64(pRead, 1, oldRowid);
