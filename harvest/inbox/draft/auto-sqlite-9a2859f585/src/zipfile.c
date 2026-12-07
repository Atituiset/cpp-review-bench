// AUTO-DRAFT from sqlite/sqlite PR #e48c8caeda727c9f1c2ba216df5a2630e0c7464e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdio.h>

typedef sqlite3_int64 i64;
typedef unsigned char u8;
/* …（同文件无关代码省略）… */
#define MIN(a,b) ((a)<(b) ? (a) : (b))
/* …（同文件无关代码省略）… */
#define ZIPFILE_BUFFER_SIZE (200*1024)
/* …（同文件无关代码省略）… */
static int zipfileReadData(
  FILE *pFile,                    /* Read from this file */
  u8 *aRead,                      /* Read into this buffer */
  i64 nRead,                      /* Number of bytes to read */
  i64 iOff,                       /* Offset to read from */
  char **pzErrmsg                 /* OUT: Error message (from sqlite3_malloc) */
){
  size_t n;
  fseek(pFile, (long)iOff, SEEK_SET);
  n = fread(aRead, 1, (long)nRead, pFile);
  if( n!=(size_t)nRead ){
    sqlite3_free(*pzErrmsg);
    *pzErrmsg = sqlite3_mprintf("error in fread()");
    return SQLITE_ERROR;
  }
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
    if( szFile==0 ){
      return SQLITE_OK;
    }
    nRead = (int)(MIN(szFile, ZIPFILE_BUFFER_SIZE));
    iOff = szFile - nRead;
    rc = zipfileReadData(pFile, aRead, nRead, iOff, &pTab->base.zErrMsg);
