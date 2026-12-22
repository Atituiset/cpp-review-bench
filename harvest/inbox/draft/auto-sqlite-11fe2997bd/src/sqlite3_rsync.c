// AUTO-DRAFT from sqlite/sqlite PR #4f2185f595b57b2c003b2420b8bd225ea8905c81
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
  // <<< BUG ANCHOR
typedef unsigned char u8;
/* …（同文件无关代码省略）… */
typedef struct SQLiteRsync SQLiteRsync;
/* …（同文件无关代码省略）… */
  u8 bWalOnly;             /* Require WAL mode */
  u8 bWatch;               /* Keep running and send changes as they occur */
  u8 bSynced;              /* A whole copy was sent, or committed */
  u8 bFirstCopy;           /* Replica: -c deadlines during the first copy */
  sqlite3_uint64 nOut;     /* Bytes transmitted */
  sqlite3_uint64 nIn;      /* Bytes received */
  unsigned int nPage;      /* Total number of pages in the database */
/* …（同文件无关代码省略）… */
#define ORIGIN_BEGIN    0x41     /* Initial message */
/* …（同文件无关代码省略）… */
#define ORIGIN_ERROR    0x43     /* Error message from the remote */
/* …（同文件无关代码省略）… */
#define ORIGIN_MSG      0x46     /* Informational message */
/* …（同文件无关代码省略）… */
#define REPLICA_ERROR   0x62     /* Error.  Report and quit. */
#define REPLICA_END     0x63     /* Replica wants to stop */
#define REPLICA_HASH    0x64     /* One or more pages hashes to report */
#define REPLICA_READY   0x65     /* Read to receive page content */
/* …（同文件无关代码省略）… */
#define REPLICA_CONFIG  0x67     /* Hash exchange configuration */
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
int readByte(SQLiteRsync *p){
  int c = fgetc(p->pIn);
  if( c!=EOF ) p->nIn++;
  return c;
}
/* …（同文件无关代码省略）… */
void writeByte(SQLiteRsync *p, int c){
  if( p->pLog ) fputc(c, p->pLog);
  fputc(c, p->pOut);
  p->nOut++;
}
/* …（同文件无关代码省略）… */
void writePow2(SQLiteRsync *p, int c){
  int n;
  if( c<0 || (c&(c-1))!=0 ){
    logError(p, "trying to read invalid page size %d\n", c);
  }
  for(n=0; c>1; n++){ c /= 2; }
  writeByte(p, n);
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
static void reportError(SQLiteRsync *p, const char *zFormat, ...){
  va_list ap;
  char *zMsg;
  unsigned int nMsg;
  va_start(ap, zFormat);
  zMsg = sqlite3_vmprintf(zFormat, ap);
  va_end(ap);
  nMsg = zMsg ? (unsigned int)strlen(zMsg) : 0;
  if( p->isRemote ){
    if( p->isReplica ){
      putc(REPLICA_ERROR, p->pOut);
    }else{
      putc(ORIGIN_ERROR, p->pOut);
    }
    writeUint32(p, nMsg);
    writeBytes(p, nMsg, zMsg);
    fflush(p->pOut);
  }else{
    fprintf(stderr, "%s\n", zMsg);
  }
  logError(p, "%s\n", zMsg);
  sqlite3_free(zMsg);
}
/* …（同文件无关代码省略）… */
** replica side waits this long at most for each message from the origin,
** which sends an empty ORIGIN_MSG every tenth of this time while it
** checks hashes, the first one at once.  The replica does not answer
** these, as it does not yet hold a copy, but the first one tells it that
** the origin runs --continuous: the replica side is not given the
** option, so that an older replica can still refuse it with a clear
** message.
**
** A deadline ends the process with a message, as a blocked read or write
** cannot be ended any other way.  On Unix it is alarm() and SIGALRM.  On
/* …（同文件无关代码省略）… */
# define WATCH_WRITE_TIMEOUT 300
/* …（同文件无关代码省略）… */
#define watchAlarmText(Z) (watchAlarmMsg = (Z))
/* …（同文件无关代码省略）… */
static VOID CALLBACK watchAlarm(PVOID pArg, BOOLEAN bFired){
  const char *z = watchAlarmMsg;
  DWORD n;
  (void)pArg;
  (void)bFired;
  WriteFile(GetStdHandle(STD_ERROR_HANDLE), z, (DWORD)strlen(z), &n, 0);
  TerminateProcess(GetCurrentProcess(), 1);
}
/* …（同文件无关代码省略）… */
static unsigned int watchTimeout(SQLiteRsync *p){
  return p->nWrTimeout ? p->nWrTimeout : WATCH_WRITE_TIMEOUT;
}
/* …（同文件无关代码省略）… */
}

/*
** On the replica side, with --continuous, start (bOn true) or cancel
** (bOn false) the deadline for the next data from the origin.  It is
** cancelled while the replica side is busy with work of its own that
** might take a while, such as hashing or a large COMMIT.
/* …（同文件无关代码省略）… */
  sqlite3_stmt *pCkHash = 0;            /* Verify hash on a single page */
  sqlite3_stmt *pCkHashN = 0;           /* Verify a multi-page hash */
  sqlite3_stmt *pInsHash = 0;           /* Record a bad hash */
  int bTimed = 0;                       /* 1: -c first copy, 2: after END */
  unsigned int nTimeout = 0;            /* Seconds for -c deadlines */
  sqlite3_int64 msBeat = 0;             /* Milliseconds between keep-alives */
  sqlite3_int64 tmWrote = 0;            /* When a keep-alive was last sent */
/* …（同文件无关代码省略）… */
      p->szPage = szPg;
      lockBytePage = (1<<30)/szPg + 1;
    }
    if( p->bWatch && p->nErr==0 ){
      /* The read transaction prevents a WAL reset, so do not wait for
      ** ever on a replica that stops during the first copy */
      nTimeout = watchTimeout(p);
      msBeat = (nTimeout>=10 ? 100 : 250)*(sqlite3_int64)nTimeout;
      tmWrote = currentTime() - msBeat;   /* The first one at once */
/* …（同文件无关代码省略）… */
  
  /* Respond to message from the replica */
  while( p->nErr<=p->nWrErr && (c = readByte(p))!=EOF && c!=REPLICA_END ){
    if( bTimed==1 && p->nErr==0
     && (c==REPLICA_HASH || c==REPLICA_CONFIG || c==REPLICA_READY)
     && currentT
