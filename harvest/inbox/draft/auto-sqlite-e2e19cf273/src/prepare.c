// AUTO-DRAFT from sqlite/sqlite PR #613060922176a9813b3190e9fcfbab2392d02320
    }
  }

#ifndef SQLITE_OMIT_VIRTUALTABLE
  if( db->pDisconnect ) sqlite3VtabUnlockList(db);
#endif
