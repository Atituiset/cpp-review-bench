// AUTO-DRAFT from sqlite/sqlite PR #4039e31d60a3730bb192705761cc430bab2b22f9
        zDistance, iNextVar,
        pTab->zDb, pTab->zName, 
        zWhere ? " WHERE " : "", zWhere,
        pQuery->K  // <<< BUG ANCHOR
    );
  }
  if( rc==SQLITE_OK ){
