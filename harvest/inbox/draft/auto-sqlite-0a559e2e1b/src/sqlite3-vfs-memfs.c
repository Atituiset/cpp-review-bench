// AUTO-DRAFT from sqlite/sqlite PR #4c7e4453d4f089061e7924ff2c6416f85bfe3c32
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <string.h>
  // <<< BUG ANCHOR
typedef struct MemfsFile MemfsFile;
/* …（同文件无关代码省略）… */
struct MemfsHandle {
  sqlite3_file base;        /* Base class.  Must be first. */
  MemfsFile *pFile;         /* The file this handle refers to */
  int eLock;                /* The lock this handle holds */
  int bReadOnly;            /* True if opened with SQLITE_OPEN_READONLY */
  int bDeleteOnClose;       /* True for SQLITE_OPEN_DELETEONCLOSE */
/* …（同文件无关代码省略）… */
#define MEMFS_MXPATHNAME 512
#define MEMFS_MXSUFFIX   64
/* …（同文件无关代码省略）… */
}

static int memfsFileControl(sqlite3_file *pFile, int op, void *pArg){
  (void)pFile;
  (void)op;
  (void)pArg;
  return SQLITE_NOTFOUND;
}

/* …（同文件无关代码省略）… */
  MemfsFile *p = 0;
  int rc = SQLITE_OK;
  char zFull[MEMFS_MXPATHNAME+MEMFS_MXSUFFIX];
  (void)pVfs;
  memset(pH, 0, sizeof(*pH));
  if( zName ){
    /* SQLite passes normalized names but some helpers in
    ** sqlite3-wasm.c call this directly. */
