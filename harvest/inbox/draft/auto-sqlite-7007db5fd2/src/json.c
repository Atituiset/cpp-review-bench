// AUTO-DRAFT from sqlite/sqlite PR #0b2dd115a6b156c64ae19e3031db3d7f5f7cd316
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stddef.h>
#include <string.h>
  // <<< BUG ANCHOR
typedef struct JsonString JsonString;
/* …（同文件无关代码省略）… */
#define JSON_INVALID_CHAR 0x99999
/* …（同文件无关代码省略）… */
#define JSTRING_OOM         0x01   /* Out of memory */
#define JSTRING_MALFORMED   0x02   /* Malformed JSONB */
/* …（同文件无关代码省略）… */
#define JSTRING_ERR         0x08   /* Error already sent to sqlite3_result */
/* …（同文件无关代码省略）… */
#define JSON_BLOB      0x10        /* Use the BLOB output format */
/* …（同文件无关代码省略）… */
static void jsonStringZero(JsonString *p){
  p->zBuf = p->zSpace;
  p->nAlloc = sizeof(p->zSpace);
  p->nUsed = 0;
  p->bStatic = 1;
}
/* …（同文件无关代码省略）… */
static void jsonStringReset(JsonString *p){
  if( !p->bStatic ) sqlite3RCStrUnref(p->zBuf);
  jsonStringZero(p);
}
/* …（同文件无关代码省略）… */
static void jsonStringOom(JsonString *p){
  p->eErr |= JSTRING_OOM;
  if( p->pCtx ) sqlite3_result_error_nomem(p->pCtx);
  jsonStringReset(p);
}
/* …（同文件无关代码省略）… */
static int jsonStringGrow(JsonString *p, u32 N){
  u64 nTotal = N<p->nAlloc ? p->nAlloc*2 : p->nAlloc+N+10;
  char *zNew;
  if( p->pCtx && p->eErr==0
   && (SQLITE_PTR_TO_INT(sqlite3_user_data(p->pCtx)) & JSON_BLOB)==0
  ){
    /* Do not grow a text result beyond SQLITE_LIMIT_LENGTH.  The extra
    ** byte is for the zero terminator.  JSONB results are exempt, since
    ** they can be smaller than the text from which they are built. */
    u64 mx = sqlite3_context_db_handle(p->pCtx)->aLimit[SQLITE_LIMIT_LENGTH];
    testcase( p->nUsed+N==mx+1 );
    if( p->nUsed+N>mx+1 ){
      sqlite3_result_error_toobig(p->pCtx);
      jsonStringReset(p);
      p->eErr |= JSTRING_ERR;
      return SQLITE_TOOBIG;
    }
    if( nTotal>mx+1 ) nTotal = mx+1;
    if( nTotal<=(u64)p->nUsed+N ){
      /* Keep room for a zero terminator after the N new bytes */
      nTotal = (u64)p->nUsed+N+1;
    }
  }
  if( p->bStatic ){
    if( p->eErr ) return 1;
    zNew = sqlite3RCStrNew(nTotal);
    if( zNew==0 ){
      jsonStringOom(p);
      return SQLITE_NOMEM;
    }
    memcpy(zNew, p->zBuf, (size_t)p->nUsed);
    p->zBuf = zNew;
    p->bStatic = 0;
  }else{
    p->zBuf = sqlite3RCStrResize(p->zBuf, nTotal);
    if( p->zBuf==0 ){
      p->eErr |= JSTRING_OOM;
      jsonStringZero(p);
      return SQLITE_NOMEM;
    }
  }
  p->nAlloc = nTotal;
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static SQLITE_NOINLINE void jsonStringExpandAndAppend(
  JsonString *p,
  const char *zIn,
  u32 N
){
  assert( N>0 );
  if( jsonStringGrow(p,N) ) return;
  memcpy(p->zBuf+p->nUsed, zIn, N);
  p->nUsed += N;
}
/* …（同文件无关代码省略）… */
static void jsonAppendRawNZ(JsonString *p, const char *zIn, u32 N){
  assert( N>0 );
  if( N+p->nUsed >= p->nAlloc ){
    jsonStringExpandAndAppend(p,zIn,N);
  }else{
    memcpy(p->zBuf+p->nUsed, zIn, N);
    p->nUsed += N;
  }
}
/* …（同文件无关代码省略）… */
static u8 jsonHexToInt(int h){
#ifdef SQLITE_ASCII
  h += 9*(1&(h>>6));
#endif
#ifdef SQLITE_EBCDIC
  h += 9*(1&~(h>>4));
#endif
  return (u8)(h & 0xf);
}
/* …（同文件无关代码省略）… */
            jsonAppendRawNZ(pOut, "\\u000b", 6);
            break;
          case 'x':
            if( sz2<4 ){
              pOut->eErr |= JSTRING_MALFORMED;
              sz2 = 2;
              break;
/* …（同文件无关代码省略）… */
        *piOut = JSON_INVALID_CHAR;
        return n;
      }
      *piOut = (jsonHexToInt(z[2])<<4) | jsonHexToInt(z[3]);
      return 4;
    }
