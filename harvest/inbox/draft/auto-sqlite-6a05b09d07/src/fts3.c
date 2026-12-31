// AUTO-DRAFT from sqlite/sqlite PR #f06e0df037b0f67a281c69bef13f92ce832aad8c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
#define GETVARINT_STEP(v, ptr, shift, mask1, mask2, var, ret) \
  v = (v & mask1) | ( (*(const unsigned char*)(ptr++)) << shift );  \
  if( (v & mask2)==0 ){ var = v; return ret; }
#define GETVARINT_INIT(v, ptr, shift, mask1, mask2, var, ret) \
  v = (*ptr++);                                               \
  if( (v & mask2)==0 ){ var = v; return ret; }
/* …（同文件无关代码省略）… */
int sqlite3Fts3GetVarintU(const char *pBuf, sqlite_uint64 *v){
  const unsigned char *p = (const unsigned char*)pBuf;
  const unsigned char *pStart = p;
  u32 a;
  u64 b;
  int shift;

  GETVARINT_INIT(a, p, 0,  0x00,     0x80, *v, 1);
  GETVARINT_STEP(a, p, 7,  0x7F,     0x4000, *v, 2);
  GETVARINT_STEP(a, p, 14, 0x3FFF,   0x200000, *v, 3);
  GETVARINT_STEP(a, p, 21, 0x1FFFFF, 0x10000000, *v, 4);
  b = (a & 0x0FFFFFFF );

  for(shift=28; shift<=63; shift+=7){
    u64 c = *p++;
    b += (c&0x7F) << shift;
    if( (c & 0x80)==0 ) break;
  }
  *v = b;
  return (int)(p - pStart);
}
/* …（同文件无关代码省略）… */
int sqlite3Fts3GetVarint(const char *pBuf, sqlite_int64 *v){
  return sqlite3Fts3GetVarintU(pBuf, (sqlite3_uint64*)v);
}
/* …（同文件无关代码省略）… */
static void fts3GetDeltaVarint(char **pp, sqlite3_int64 *pVal){
  sqlite3_int64 iVal;
  *pp += sqlite3Fts3GetVarint(*pp, &iVal);
  *pVal = (sqlite3_int64)((sqlite3_uint64)*pVal + (sqlite3_uint64)iVal);
}
/* …（同文件无关代码省略）… */
#define FTS3_POSVAL_OK(X) ((X)>=2 && (X)<=((sqlite3_int64)0x7fffffff+2))
/* …（同文件无关代码省略）… */
      ** expressions like (iPos1+nToken) below cannot overflow.  */
      fts3GetDeltaVarint(&p1, &iPos1);
      fts3GetDeltaVarint(&p2, &iPos2);
      if( !FTS3_POSVAL_OK(iPos1) || !FTS3_POSVAL_OK(iPos2) ) break;
      iPos1 -= 2;
      iPos2 -= 2;

/* …（同文件无关代码省略）… */
        if( (!isSaveLeft && iPos2<=(iPos1+nToken)) || iPos2<=iPos1 ){
          if( (*p2&0xFE)==0 ) break;
          fts3GetDeltaVarint(&p2, &iPos2);
          if( !FTS3_POSVAL_OK(iPos2) ) break;
          iPos2 -= 2;
        }else{
          if( (*p1&0xFE)==0 ) break;
          fts3GetDeltaVarint(&p1, &iPos1);
          if( !FTS3_POSVAL_OK(iPos1) ) break;
          iPos1 -= 2;
        }
      }
/* …（同文件无关代码省略）… */

  assert( nDist>0 );
  if( bDescDoclist ){
    aOut = sqlite3_malloc64((sqlite3_int64)*pnRight + FTS3_VARINT_MAX);
    if( aOut==0 ) return SQLITE_NOMEM;
    pOutEnd = &aOut[*pnRight + FTS3_VARINT_MAX];
  }else{
/* …（同文件无关代码省略）… */

  *pnRight = (int)(p - aOut);
  if( bDescDoclist ){
    sqlite3_free(aRight);
    *paRight = aOut;
  }
