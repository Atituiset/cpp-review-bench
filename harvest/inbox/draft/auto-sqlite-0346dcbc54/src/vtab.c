// AUTO-DRAFT from sqlite/sqlite PR #6e5523c7d53e76269b6ad902ca817772e4e90e2e
void sqlite3VtabLock(VTable *pVTab){
  pVTab->nRef++;
}
/* …（同文件无关代码省略）… */
static int growVTrans(sqlite3 *db){
  const int ARRAY_INCR = 5;
  // <<< BUG ANCHOR
  /* Grow the sqlite3.aVTrans array if required */
  if( (db->nVTrans%ARRAY_INCR)==0 ){
    VTable **aVTrans;
/* …（同文件无关代码省略）… */
static void addToVTrans(sqlite3 *db, VTable *pVTab){
  /* Add pVtab to the end of sqlite3.aVTrans */
  db->aVTrans[db->nVTrans++] = pVTab;
  sqlite3VtabLock(pVTab);
}
/* …（同文件无关代码省略）… */
    }

    /* Invoke the xBegin method. If successful, add the vtab to the
    ** sqlite3.aVTrans[] array. */
    rc = growVTrans(db);
    if( rc==SQLITE_OK ){
      rc = pModule->xBegin(pVTab->pVtab);
      if( rc==SQLITE_OK ){
        int iSvpt = db->nStatement + db->nSavepoint;
        addToVTrans(db, pVTab);
        if( iSvpt && pModule->xSavepoint ){
          pVTab->iSavepoint = iSvpt;
          rc = pModule->xSavepoint(pVTab->pVtab, iSvpt-1);
        }
      }
    }
  }
