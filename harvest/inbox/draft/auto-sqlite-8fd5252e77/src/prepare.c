// AUTO-DRAFT from sqlite/sqlite PR #6f969cc9a2cc2327dc6a85bdc6e67cd40b16d783
  }
  // <<< BUG ANCHOR
#ifndef SQLITE_OMIT_VIRTUALTABLE
  if( db->pDisconnect ) sqlite3VtabUnlockList(db);
#endif

  if( nBytes>=0 && (nBytes==0 || zSql[nBytes-1]!=0) ){
