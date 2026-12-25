// AUTO-DRAFT from sqlite/sqlite PR #ea1159b02100593d56196fa8f51d17a2e981b4a1
      }
      if( nRhs<pOrigRhs->nExpr ){
        ExprClearProperty(pNew, EP_Subrtn); /* See bug 2026-10-16T22:07:15Z */
      }
      sqlite3ExprListDelete(db, pOrigRhs);
      if( pOrigLhs ){
