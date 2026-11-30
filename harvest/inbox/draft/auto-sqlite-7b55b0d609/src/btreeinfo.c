// AUTO-DRAFT from sqlite/sqlite PR #21e3a169108e17ae2a6cdac925f80e366e5cc471
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

  assert( rc==SQLITE_OK || pTab==0 );
  if( pTab ){
    pTab->db = db;
  }
  *ppVtab = (sqlite3_vtab*)pTab;
  return rc;
