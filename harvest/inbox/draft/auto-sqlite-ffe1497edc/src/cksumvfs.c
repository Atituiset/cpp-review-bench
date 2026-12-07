// AUTO-DRAFT from sqlite/sqlite PR #46d602a3945b411a03743fe162d7403d97e1aa42
typedef struct CksmFile CksmFile;
/* …（同文件无关代码省略）… */
#define ORIGFILE(p) ((sqlite3_file*)(((CksmFile*)(p))+1))
/* …（同文件无关代码省略）… */
  cksmUnfetch                     /* xUnfetch */
};

/* Do byte swapping on a unsigned 32-bit integer */
#define BYTESWAP32(x) ( \
    (((x)&0x000000FF)<<24) + (((x)&0x0000FF00)<<8)  \
/* …（同文件无关代码省略）… */
static int cksmUnfetch(sqlite3_file *pFile, sqlite3_int64 iOfst, void *pPage){
  pFile = ORIGFILE(pFile);
  if( pFile->pMethods->iVersion>2 && pFile->pMethods->xUnfetch ){
    return pFile->pMethods->xUnfetch(pFile, iOfst, pPage);
  }
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
  pFile->pMethods = &cksm_io_methods;
  rc = pSubVfs->xOpen(pSubVfs, zName, pSubFile, flags, pOutFlags);
  if( rc ) goto cksm_open_done;
  p->zFName = zName;
cksm_open_done:
  if( rc ) pFile->pMethods = 0;
