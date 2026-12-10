// AUTO-DRAFT from sqlite/sqlite PR #28836e00ce1559d16cc9594513c5596a124061f9
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define VEC1_DISTANCE_COS  2
/* …（同文件无关代码省略）… */
typedef struct Vec1Tab Vec1Tab;
/* …（同文件无关代码省略）… */
#define VEC1_MODEL_INDEX    0x01
/* …（同文件无关代码省略）… */
typedef struct Vec1Csr Vec1Csr;
/* …（同文件无关代码省略）… */
typedef struct Vec1Filter Vec1Filter;
/* …（同文件无关代码省略）… */
typedef struct Vec1Query Vec1Query;
/* …（同文件无关代码省略）… */
#define VEC1_OP_EQ      'A'
#define VEC1_OP_LT      'B'
#define VEC1_OP_GT      'C'
#define VEC1_OP_LE      'D'
#define VEC1_OP_GE      'E'
#define VEC1_OP_IS      'F'
/* …（同文件无关代码省略）… */
#define VEC1_OP_NOTNULL 'H'
#define VEC1_OP_IN      'I'
/* …（同文件无关代码省略）… */
static void vec1VtabError(Vec1Tab *pTab, const char *zFmt, ...){
  char *zMsg = 0;
  va_list ap;
  va_start(ap, zFmt);
  zMsg = sqlite3_vmprintf(zFmt, ap);
  va_end(ap);
  sqlite3_free(pTab->base.zErrMsg);
  pTab->base.zErrMsg = zMsg;
}
/* …（同文件无关代码省略）… */
static int vec1PrepareSql(
  Vec1Tab *pTab, 
  sqlite3_stmt **ppStmt,
  const char *zFmt, 
  ...
){
  char *zSql = 0;
  int rc = SQLITE_OK;
  va_list ap;

  va_start(ap, zFmt);
  zSql = sqlite3_vmprintf(zFmt, ap);
  va_end(ap);

  *ppStmt = 0;
  if( zSql ){
    rc = sqlite3_prepare_v2(pTab->db, zSql, -1, ppStmt, 0);
    sqlite3_free(zSql);
    if( rc!=SQLITE_OK ){
      vec1VtabError(pTab, "%s", sqlite3_errmsg(pTab->db));
    }
  }else{
    rc = SQLITE_NOMEM;
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static void vec1QueryFree(Vec1Query *pQuery){
  if( pQuery ){
    int ii;
    for(ii=0; ii<pQuery->nFilter; ii++){
      sqlite3_free(pQuery->aFilter[ii].pPtr);
    }
    sqlite3_free(pQuery->heap.aRes);
    sqlite3_free(pQuery->aBucket);
    sqlite3_free(pQuery);
  }
}
/* …（同文件无关代码省略）… */
static int vec1QueryToSql(Vec1Csr *pCsr){
  Vec1Tab *pTab = (Vec1Tab*)(pCsr->base.pVtab);
  Vec1Query *pQuery = pCsr->pQuery;
  int ii;
  int rc = SQLITE_OK;
  char *zWhere = 0;

  int iNextVar = 1;

  sqlite3_str *pWhere = sqlite3_str_new(pTab->db);
  const char *zAnd = "";

  for(ii=0; ii<pQuery->nFilter; ii++){
    Vec1Filter *p = &pQuery->aFilter[ii];
    int bRhs = 1;
    const char *zOp = "";
    if( p->vop==VEC1_OP_IN ){
      int jj;
      sqlite3_str_appendf(pWhere, "%sc%d IN(?%d", zAnd, p->iMeta, iNextVar++);
      for(jj=2; jj<=p->iVal; jj++){
        sqlite3_str_appendf(pWhere, ", ?%d", iNextVar++);
      }
      ii += (int)p->iVal;
      sqlite3_str_appendf(pWhere, ")");
    }else{
      switch( p->vop ){
        case VEC1_OP_EQ: zOp = "="; break;
        case VEC1_OP_LT: zOp = "<"; break;
        case VEC1_OP_GT: zOp = ">"; break;
        case VEC1_OP_LE: zOp = "<="; break;
        case VEC1_OP_GE: zOp = ">="; break;
        case VEC1_OP_IS: zOp = "IS"; break;
        default:
          assert( p->vop==VEC1_OP_NOTNULL );
          zOp = "IS NOT NULL"; 
          bRhs = 0; 
          break;
      }
  
      sqlite3_str_appendf(pWhere, "%sc%d %s", zAnd, p->iMeta, zOp);

      if( bRhs ){
        sqlite3_str_appendf(pWhere, " ?%d", iNextVar++);
      }
    }
    zAnd = " AND ";
  }

  rc = sqlite3_str_errcode(pWhere);
  zWhere = sqlite3_str_finish(pWhere);

  if( rc==SQLITE_OK ){
    const char *zDistance = "vec1_l2_distance";
    if( pTab->mod.hdr.eDistance==VEC1_DISTANCE_COS ){
      zDistance = "vec1_cos_distance";
    }

    rc = vec1PrepareSql(pTab, &pCsr->pStmt,
        "SELECT *, %s(?%d, vector) AS d FROM %Q.'%q_base'%s%s "
        "ORDER BY d LIMIT %lld",
        zDistance, iNextVar,
        pTab->zDb, pTab->zName, 
        zWhere ? " WHERE " : "", zWhere,
        pQuery->K
    );
  }
  if( rc==SQLITE_OK ){
    int n = pTab->cfg.nElem * sizeof_f32;
    rc = sqlite3_bind_blob(
        pCsr->pStmt, iNextVar, pQuery->aVector, n, SQLITE_TRANSIENT
    );
    iNextVar = 1;
    for(ii=0; rc==SQLITE_OK && ii<pQuery->nFilter; ii++){
      Vec1Filter *p = &pQuery->aFilter[ii];
      if( p->vop!=VEC1_OP_IN && p->vop!=VEC1_OP_NOTNULL ){
        switch( p->eType ){
          case SQLITE_NULL:
            break;
          case SQLITE_INTEGER:
            sqlite3_bind_int64(pCsr->pStmt, iNextVar, p->iVal);
            break;
          case SQLITE_FLOAT:
            sqlite3_bind_double(pCsr->pStmt, iNextVar, p->fVal);
            break;
          case SQLITE_TEXT:
            rc = sqlite3_bind_text(pCsr->pStmt, 
                iNextVar, (const char*)p->pPtr, (int)p->iVal, SQLITE_TRANSIENT
            );
            break;
          default:
            assert( p->eType==SQLITE_BLOB );
            rc = sqlite3_bind_blob(
                pCsr->pStmt, iNextVar, p->pPtr, (int)p->iVal, SQLITE_TRANSIENT
            );
            break;
        }

        iNextVar++;
      }
    }
  }

  vec1QueryFree(pQuery);
  pCsr->pQuery = 0;
  pCsr->bSqlNNQuery = 1;
  sqlite3_free(zWhere);
  return rc;
}
/* …（同文件无关代码省略）… */
    }

    if( rc==SQLITE_OK ){
      if( (pTab->mod.hdr.flags & VEC1_MODEL_INDEX)==0 ){
        rc = vec1QueryToSql(pCsr);
        assert( pCsr->pQuery==0 );
        assert( pCsr->bSqlNNQuery );
