// AUTO-DRAFT from sqlite/sqlite PR #cecd2363bdacb3e7a8e1035439e0e1c38b1ff0a6
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
#include <string.h>
#include <time.h>
  // <<< BUG ANCHOR
typedef struct SQLiteRsync SQLiteRsync;
/* …（同文件无关代码省略）… */
#define ORIGIN_MSG      0x46     /* Informational message */
/* …（同文件无关代码省略）… */
#define REPLICA_MSG     0x66     /* Informational message */
/* …（同文件无关代码省略）… */
static void logError(SQLiteRsync *p, const char *zFormat, ...){
  if( p->zErrFile ){
    FILE *pErr = fopen(p->zErrFile, "a");
    if( pErr ){
      va_list ap;
      va_start(ap, zFormat);
      vfprintf(pErr, zFormat, ap);
      va_end(ap);
      fclose(pErr);
    }
  }
  p->nErr++;
}
/* …（同文件无关代码省略）… */
static int writeUint32(SQLiteRsync *p, unsigned int x){
  unsigned char buf[4];
  buf[3] = x & 0xff;
  x >>= 8;
  buf[2] = x & 0xff;
  x >>= 8;
  buf[1] = x & 0xff;
  x >>= 8;
  buf[0] = x;
  if( p->pLog ) fwrite(buf, sizeof(buf), 1, p->pLog);
  if( fwrite(buf, sizeof(buf), 1, p->pOut)!=1 ){
    logError(p, "failed to write 32-bit integer 0x%x\n", x);
    p->nWrErr++;
    return 1;
  }
  p->nOut += 4;
  return 0;
}
/* …（同文件无关代码省略）… */
void writeBytes(SQLiteRsync *p, int nByte, const void *pData){
  if( p->pLog ) fwrite(pData, 1, nByte, p->pLog);
  if( fwrite(pData, 1, nByte, p->pOut)==nByte ){
    p->nOut += nByte;
  }else{
    logError(p, "failed to write %d bytes\n", nByte);
    p->nWrErr++;
  }
}
/* …（同文件无关代码省略）… */
static void infoMsg(SQLiteRsync *p, const char *zFormat, ...){
  va_list ap;
  char *zMsg;
  unsigned int nMsg;
  va_start(ap, zFormat);
  zMsg = sqlite3_vmprintf(zFormat, ap);
  va_end(ap);
  nMsg = zMsg ? (unsigned int)strlen(zMsg) : 0;
  if( p->isRemote ){
    if( p->isReplica ){
      putc(REPLICA_MSG, p->pOut);
    }else{
      putc(ORIGIN_MSG, p->pOut);
    }
    writeUint32(p, nMsg);
    writeBytes(p, nMsg, zMsg);
    fflush(p->pOut);
  }else{
    printf("%s\n", zMsg);
  }
  sqlite3_free(zMsg);
}
/* …（同文件无关代码省略）… */
# define watchDeadline(N) alarm(N)
/* …（同文件无关代码省略）… */
          watchDeadline(nTimeout);
          infoMsg(p, "warning: checkpoint of the origin failed: %s;"
                     " its WAL may grow", sqlite3_errstr(rc));
          fflush(stdout);
          watchDeadline(0);
        }
        tmEnd = currentTime();
/* …（同文件无关代码省略）… */
sqlite3_int64 currentTime(void){
  sqlite3_int64 now = 0;
  sqlite3_vfs *pVfs = sqlite3_vfs_find(0);
  if( pVfs && pVfs->iVersion>=2 && pVfs->xCurrentTimeInt64!=0 ){
    pVfs->xCurrentTimeInt64(pVfs, &now);
  }
  return now;
}
/* …（同文件无关代码省略）… */
  if( ctx.pLog ) fclose(ctx.pLog);
  tmEnd = currentTime();
  tmElapse = tmEnd - tmStart;  /* Elapse time in milliseconds */
  if( ctx.nErr && ctx.bWatch && ctx.bSynced ){
    /* Each transaction since the first copy was applied whole */
    printf("Replication stopped due to errors;"
           " the replica holds the last complete transaction\n");
  }else if( ctx.nErr ){
    printf("Databases were not synced due to errors\n");
  }
  if( ctx.eVerbose>=1 ){
    char *zMsg;
