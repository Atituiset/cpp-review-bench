// AUTO-DRAFT from sqlite/sqlite PR #8fe4b6be6b8202f25d050e47e02f1d4d86f1db27
#define rbuIsVacuum(p) ((p)->zTarget==0)
/* …（同文件无关代码省略）… */
  rc = p->pReal->pMethods->xFileSize(p->pReal, pSize);

  /* If this is an RBU vacuum operation and this is the target database,
  ** pretend that it has at least one page. Otherwise, SQLite will not
  ** check for the existence of a *-wal file. rbuVfsRead() contains 
  ** similar logic.  */
  if( rc==SQLITE_OK && *pSize==0 
   && p->pRbu && rbuIsVacuum(p->pRbu) 
   && (p->openFlags & SQLITE_OPEN_MAIN_DB)
  ){
    *pSize = 1024;
  }
  return rc;
}
