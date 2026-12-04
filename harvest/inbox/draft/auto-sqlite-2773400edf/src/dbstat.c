// AUTO-DRAFT from sqlite/sqlite PR #11f44a0016f71cb7c1080778626596e790455886
    switch( pIdxInfo->aConstraint[i].iColumn ){
      case 0: {    /* name */
        const char *zColl = sqlite3_vtab_collation(pIdxInfo, i);
        if( zColl && sqlite3StrICmp(zColl, sqlite3StrBINARY)==0 ){  // <<< BUG ANCHOR
          iName = i;
        }
        break;
      }
      case 10: {   /* schema */
        iSchema = i;
        break;
      }
      case 11: {   /* aggregate */
