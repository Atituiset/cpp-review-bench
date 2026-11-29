// AUTO-DRAFT from sqlite/sqlite PR #df59a8503f45c3d64fd133e844f18fe3ee0109f8
      if( 0==sqlite3_stricmp(pUsing->a[k].zName, zOld) ) break;
    }
    if( k>=pUsing->nId ) continue;
    for(j=0; ALWAYS(j<i); j++){  // <<< BUG ANCHOR
      pLeft = pSrc->a[j].pSTab;
      if( ALWAYS(pLeft) && sqlite3ColumnIndex(pLeft, zOld)>=0 ) break;
    }
    if( pItem->pSTab==pCtx->pTab || pLeft==pCtx->pTab ){
      int isNat = pItem->fg.isSynthUsing;
