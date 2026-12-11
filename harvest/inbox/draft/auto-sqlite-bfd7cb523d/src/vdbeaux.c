// AUTO-DRAFT from sqlite/sqlite PR #24f9179e0ffbab3b6d9472e028f84bcc16a2d034
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <time.h>
  // <<< BUG ANCHOR
    sqlite3ConnectionUnlocked(db);
  }

  /* Do any pending schema resets that were deferred because multiple
  ** VDBEs where active at the same time.
  */
  if( db->bPendingSchemaReset && db->nVdbeActive==0 ){
    sqlite3ResetOneSchema(db, -1, 0);
  }

  assert( db->nVdbeActive>0 || db->autoCommit==0 || db->nStatement==0 );
  return (p->rc==SQLITE_BUSY ? SQLITE_BUSY : SQLITE_OK);
}
