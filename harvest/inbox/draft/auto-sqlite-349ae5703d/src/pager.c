// AUTO-DRAFT from sqlite/sqlite PR #534d945ddbd5f51d67d070be11fae55804546566
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
#define JOURNAL_PG_SZ(pPager)  ((pPager->pageSize) + 8)
/* …（同文件无关代码省略）… */
#define JOURNAL_HDR_SZ(pPager) (pPager->sectorSize)
/* …（同文件无关代码省略）… */
    ** working in no-sync mode. This means that the rest of the journal
    ** file consists of pages, there are no more journal headers. Compute
    ** the value of nRec based on this assumption.
    */
    if( nRec==0xffffffff ){
      assert( pPager->journalOff==JOURNAL_HDR_SZ(pPager) );
      nRec = (int)((szJ - JOURNAL_HDR_SZ(pPager))/JOURNAL_PG_SZ(pPager));
    }

    /* If nRec is 0 and this rollback is of a transaction created by this
