// AUTO-DRAFT from sqlite/sqlite PR #7b897250c9dd972f6e7622293a89aca4490c6b44
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <string.h>
  // <<< BUG ANCHOR
  return (pCur->zPath==0);
}

/*
** xFilter callback.
**
/* …（同文件无关代码省略）… */
      }
    }
  }
  if( pCur->zBase ){
    pCur->nBase = (int)strlen(pCur->zBase)+1;
    pCur->zPath = sqlite3_mprintf("%s/%s", pCur->zBase, zDir);
  }else{
