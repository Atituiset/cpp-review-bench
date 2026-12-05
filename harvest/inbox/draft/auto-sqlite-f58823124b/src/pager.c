// AUTO-DRAFT from sqlite/sqlite PR #e1c58211b5a34c51e436b8638776c192cef3a14c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <string.h>
  // <<< BUG ANCHOR
# define pagerUseWal(x) ((x)->pWal!=0)
/* …（同文件无关代码省略）… */
static int pagerIsSuperJrnlName(const char *zSuper){
  const int nSuper = sqlite3Strlen30(zSuper);
  int ii;

#ifdef SQLITE_ENABLE_8_3_NAMES
  if( nSuper<4 ) return 0;
  if( zSuper[nSuper-3]!='9' ) return 0;
  if( sqlite3Isxdigit(zSuper[nSuper-2])==0 ) return 0;
  if( sqlite3Isxdigit(zSuper[nSuper-1])==0 ) return 0;
  if( zSuper[nSuper-4]=='.' ) return 1;
#endif
  if( nSuper<12 ) return 0;
  if( memcmp(&zSuper[nSuper-12], "-mj", 3) ) return 0;
  if( zSuper[nSuper-3]!='9' ) return 0;
  for(ii=nSuper-9; ii<nSuper; ii++){
    if( sqlite3Isxdigit(zSuper[ii])==0 ) return 0;
  }
  return 1;
}
/* …（同文件无关代码省略）… */
  assert( !pagerUseWal(pPager) );
  assert( zSuper==0 || pagerIsSuperJrnlName(zSuper) );

  if( !zSuper
   || pPager->journalMode==PAGER_JOURNALMODE_MEMORY
   || !isOpen(pPager->jfd)
   || pPager->zJournal==0
  ){
    return SQLITE_OK;
  }
