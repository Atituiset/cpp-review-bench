// AUTO-DRAFT from sqlite/sqlite PR #ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stdio.h>
  // <<< BUG ANCHOR
typedef struct Fts5FullTable Fts5FullTable;
/* …（同文件无关代码省略）… */
    return SQLITE_ERROR;
  }

  idxStr = (char*)sqlite3_malloc64((i64)pInfo->nConstraint * 8 + 1);
  if( idxStr==0 ) return SQLITE_NOMEM;
  pInfo->idxStr = idxStr;
/* …（同文件无关代码省略）… */
static void fts5SetVtabError(Fts5FullTable *p, const char *zFormat, ...){
  va_list ap;                     /* ... printf arguments */
  va_start(ap, zFormat);
  sqlite3_free(p->p.base.zErrMsg);
  p->p.base.zErrMsg = sqlite3_vmprintf(zFormat, ap);
  va_end(ap);
}
/* …（同文件无关代码省略）… */
static int fts5CheckTokenizeError(Fts5FullTable *pTab){
  if( pTab->bTokenizeError ){
    fts5SetVtabError(pTab, "fts5 tokenizer error");
    return SQLITE_ERROR;
  }
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
  int iIdxStr = 0;
  Fts5Expr *pExpr = 0;

  assert( pConfig->bLock==0 );
  rc = fts5CheckTokenizeError(pTab);
  if( rc!=SQLITE_OK ) return rc;
  if( pCsr->ePlan ){
