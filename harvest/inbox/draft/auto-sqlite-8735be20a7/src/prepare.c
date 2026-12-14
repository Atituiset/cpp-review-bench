// AUTO-DRAFT from sqlite/sqlite PR #0fe0bc3d2534668aa2bc42ba197ca73362428700
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

# define SQLITE_MAX_PREPARE_RETRY 25
/* …（同文件无关代码省略）… */
    return SQLITE_MISUSE_BKPT;
  }
  sqlite3_mutex_enter(db->mutex);
  sqlite3BtreeEnterAll(db);
  do{
    /* Make multiple attempts to compile the SQL, until it either succeeds
/* …（同文件无关代码省略）… */
  }while( (rc==SQLITE_ERROR_RETRY && ALWAYS(cnt<=SQLITE_MAX_PREPARE_RETRY))
       || (rc==SQLITE_SCHEMA && (sqlite3ResetOneSchema(db,-1,0), cnt)==1) );
  sqlite3BtreeLeaveAll(db);
  assert( rc!=SQLITE_ERROR_RETRY );
  rc = sqlite3ApiExit(db, rc);
  assert( (rc&db->errMask)==rc );
