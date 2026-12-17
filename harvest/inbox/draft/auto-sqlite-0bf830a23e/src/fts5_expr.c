// AUTO-DRAFT from sqlite/sqlite PR #2f98790dd224128726c92a5771334d50fbab5f3a
        if( bMatch==0 ) break;
      }else{
        Fts5IndexIter *pIter = pPhrase->aTerm[0].pIter;
        fts5BufferSet(&rc, &pPhrase->poslist, pIter->nData, pIter->pData);  // <<< BUG ANCHOR
      }
    }
