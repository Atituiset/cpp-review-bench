// AUTO-DRAFT from sqlite/sqlite PR #195a22d96d723a838ef7035943083239fa1a4de0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

  assert( v!=0 || pParse->nErr );
  assert( db->mallocFailed==0 || pParse->nErr );
  if( pParse->nErr==0 ){
    /* A minimum of one cursor is required if autoincrement is used
    *  See ticket [a696379c1f08866] */
    assert( pParse->usesAinc==0 || pParse->nTab>0 );
