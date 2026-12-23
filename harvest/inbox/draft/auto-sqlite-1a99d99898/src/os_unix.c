// AUTO-DRAFT from sqlite/sqlite PR #cf4fce1aa0cf8ce0c8b998f4fd9d240d6af83f52
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>
  // <<< BUG ANCHOR
#define osFtruncate ((int(*)(int,off_t))aSyscall[6].pCurrent)
/* …（同文件无关代码省略）… */
** Retry ftruncate() calls that fail due to EINTR
**
** All calls to ftruncate() within this file should be made through
** this wrapper.  On the Android platform, bypassing the logic below
** could lead to a corrupt database.
*/
static int robust_ftruncate(int h, sqlite3_int64 sz){
  int rc;
#ifdef __ANDROID__
  /* On Android, ftruncate() always uses 32-bit offsets, even if
  ** _FILE_OFFSET_BITS=64 is defined. This means it is unsafe to attempt to
  ** truncate a file to any size larger than 2GiB. Silently ignore any
  ** such attempts.  */
  if( sz>(sqlite3_int64)0x7FFFFFFF ){
    rc = SQLITE_OK;
  }else
#endif
  do{ rc = osFtruncate(h,sz); }while( rc<0 && errno==EINTR );
  return rc;
}
