// AUTO-DRAFT from sqlite/sqlite PR #2e21a28e8d6f579abceae3e995797a866e83356e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

#define FTS5_SEGITER_ONETERM 0x01
/* …（同文件无关代码省略）… */
      int nTerm = 0;
      int nList;
      sqlite3Fts5HashScanNext(p->pHash);
      sqlite3Fts5HashScanEntry(p->pHash, &zTerm, &nTerm, &pList, &nList);
      if( pList==0 ) goto next_none_eof;
      pIter->pLeaf->p = (u8*)pList;
/* …（同文件无关代码省略）… */
    assert( (pIter->flags & FTS5_SEGITER_ONETERM) || pbNewTerm );
    if( 0==(pIter->flags & FTS5_SEGITER_ONETERM) ){
      sqlite3Fts5HashScanNext(p->pHash);
      sqlite3Fts5HashScanEntry(p->pHash, &zTerm, &nTerm, &pList, &nList);
    }
    if( pList==0 ){
