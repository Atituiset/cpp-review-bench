// AUTO-DRAFT from sqlite/sqlite PR #1b33c3b539713eeaddb5709e3ca1543c6ba89548
      char *p1;
      char *p2;
      char *aOut;
      i64 nAlloc = (i64)nPoslist*2 + FTS3_BUFFER_PADDING;  // <<< BUG ANCHOR

      if( nMaxUndeferred>iPrev ){
        p1 = aPoslist;
        p2 = pPhrase->doclist.pList;
        nDistance = nMaxUndeferred - iPrev;
      }else{
        p1 = pPhrase->doclist.pList;
        p2 = aPoslist;
        nDistance = iPrev - nMaxUndeferred;
      }

      aOut = (char *)sqlite3Fts3MallocZero(nAlloc);
      if( !aOut ){
