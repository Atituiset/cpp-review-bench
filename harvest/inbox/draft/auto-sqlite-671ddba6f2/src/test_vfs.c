// AUTO-DRAFT from sqlite/sqlite PR #e43167d721c9cb5e28967181f331bd1edd56c400
      { SQLITE_FCNTL_COMMIT_ATOMIC_WRITE, "COMMIT_ATOMIC_WRITE" },
      { SQLITE_FCNTL_ZIPVFS, "ZIPVFS" },
      { SQLITE_FCNTL_LOCK_TIMEOUT, "LOCK_TIMEOUT" },
    };
    int i;
    for(i=0; i<sizeof(aF)/sizeof(aF[0]); i++){
