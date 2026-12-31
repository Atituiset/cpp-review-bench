// AUTO-DRAFT from sqlite/sqlite PR #b00895490b2ca636f4081677055844e4c767518d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
        assert( pIdx==0 || pIdx->aiColumn[i]>=0 );
  #ifndef SQLITE_OMIT_AUTHORIZATION
        /* Request permission to read the parent key columns. If the 
        ** authorization callback returns SQLITE_IGNORE, behave as if any
        ** values read from the parent table are NULL. */
        if( db->xAuth ){
          int rcauth;
          char *zCol = pTo->aCol[pIdx ? pIdx->aiColumn[i] : pTo->iPKey].zCnName;
          rcauth = sqlite3AuthReadCol(pParse, pTo->zName, zCol, iDb);
          bIgnore = (rcauth==SQLITE_IGNORE);
        }
  #endif
      }
