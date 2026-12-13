// AUTO-DRAFT from sqlite/sqlite PR #f9cbbafe7690782bd10369169e0576fbdc771180
    }
  }

  if( rc==SQLITE_OK && pRet->zContentRowid==0 ){
    pRet->zContentRowid = sqlite3Fts5Strndup(&rc, "rowid", -1);
  }
