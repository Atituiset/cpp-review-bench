// AUTO-DRAFT from sqlite/sqlite PR #5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <string.h>

#if SQLITE_MAX_TRIGGER_STEPS<0 || SQLITE_MAX_TRIGGER_STEPS>65535
# error SQLITE_MAX_TRIGGER_STEPS must be between 0 and 65535
#endif
#if SQLITE_MAX_RECURSION<0 \
 || (SQLITE_MAX_RECURSION>0 && SQLITE_MAX_RECURSION<5)
# error SQLITE_MAX_RECURSION must be either 0 or at least 5
/* …（同文件无关代码省略）… */
  assert( sizeof(db->aLimit)==sizeof(aHardLimit) );
  memcpy(db->aLimit, aHardLimit, sizeof(db->aLimit));
  db->aLimit[SQLITE_LIMIT_WORKER_THREADS] = SQLITE_DEFAULT_WORKER_THREADS;
  db->autoCommit = 1;
  db->nextAutovac = -1;
  db->szMmap = sqlite3GlobalConfig.szMmap;
