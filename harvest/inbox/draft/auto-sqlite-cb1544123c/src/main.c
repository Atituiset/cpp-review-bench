// AUTO-DRAFT from sqlite/sqlite PR #d5745949f296ad75807d87e1697f87cf683efa15
      }
    }
  }
  for(p=sqliteHashFirst(&db->aModule); p; p=sqliteHashNext(p)){
    Module *pMod = (Module *)sqliteHashData(p);
    if( pMod->pEpoTab ){
