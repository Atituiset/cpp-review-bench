// AUTO-DRAFT from sqlite/sqlite PR #d60b63001e728dc68e255384c82e0e90c6ae0718
      char *pList;
      int nList;
      int rc = sqlite3Fts3DeferredTokenList(pDeferred, &pList, &nList);
      if( rc!=SQLITE_OK ) return rc;  // <<< BUG ANCHOR

      if( pList==0 ){
        sqlite3_free(aPoslist);
