// AUTO-DRAFT from sqlite/sqlite PR #36982701166fb4a5b0e11933967edc9d39a232cb
    pCur->iRowid = -1;
  }else{
    pCur->iRowid++;
    while( i<pTab->nCol ){  // <<< BUG ANCHOR
      sqlite3_free(pCur->azVal[i]);
      pCur->azVal[i] = sqlite3_mprintf("");
      pCur->aLen[i] = 0;
      i++;
    }
  }
  return SQLITE_OK;
}
