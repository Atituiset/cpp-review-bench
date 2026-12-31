// AUTO-DRAFT from sqlite/sqlite PR #81b41808b828ca1da7ecf4d81ce99b8a3690bf29
            for(iCol=0; iCol<pInfo->nCol; iCol++){
              u32 iVal;
              sqlite3_int64 nToken;
              a += sqlite3Fts3GetVarint(a, &nToken);  // <<< BUG ANCHOR
              if( a>pEnd ){
                rc = SQLITE_CORRUPT_VTAB;
                break;
