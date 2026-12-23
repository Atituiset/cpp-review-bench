// AUTO-DRAFT from sqlite/sqlite PR #50453c025c7b71cf55993ac07cc86350e9cd8385
    const char *zDb = db->aDb[sqlite3SchemaToIndex(db, pTab->pSchema)].zDbSName;
    const char *zCol = pTab->aCol[iCol].zCnName;
    if( sqlite3AuthCheck(pParse, SQLITE_ALTER_TABLE, zDb, pTab->zName, zCol) ){
      pTab = 0;  // <<< BUG ANCHOR
    }
  }
#endif
