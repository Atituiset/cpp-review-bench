// AUTO-DRAFT from sqlite/sqlite PR #df59a8503f45c3d64fd133e844f18fe3ee0109f8
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
    if( OK_IF_ALWAYS_TRUE(p->pWinDefn) ){
      sqlite3WindowListDelete(db, p->pWinDefn);
    }
    /* p->pWin is always NULL here, as far as anyone knows.  But a subtle
    ** elsewhere might change that.  It was sometimes non-NULL in
    ** check-in 2026-11-26T23:17:14.966Z, for example. */
    while( NEVER(p->pWin) ){
      assert( p->pWin->ppThis==&p->pWin );
      sqlite3WindowUnlinkFromSelect(p->pWin);
    }
