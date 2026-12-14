// AUTO-DRAFT from sqlite/sqlite PR #2c52abc684c3131346f8ec15bfff7c44deacecf1
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>


  iDb = pOp->p1;
  assert( iDb>=0 && iDb<db->nDb );
  assert( DbHasProperty(db, iDb, DB_SchemaLoaded)
           || db->mallocFailed
           || (CORRUPT_DB && (db->flags & SQLITE_NoSchemaError)!=0) );

  /* ParseSchema is never invoked on a read-only database */
