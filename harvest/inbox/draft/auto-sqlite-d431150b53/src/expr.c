// AUTO-DRAFT from sqlite/sqlite PR #e886c70c579e9dbd33339dd80e9cf192d76c4681
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

   || (pExpr->op==TK_AGG_COLUMN && pExpr->y.pTab!=0)
  ){
    assert( ExprUseYTab(pExpr) && pExpr->y.pTab!=0 );
    /* A rowid is numeric, so sqlite3ExprDataType() has already returned. */
    if( ALWAYS(pExpr->iColumn>=0)
     && (pExpr->y.pTab->aCol[pExpr->iColumn].colFlags & COLFLAG_NOTTEXT)!=0
/* …（同文件无关代码省略）… */
      int j;
      assert( ExprUseYTab(p) );
      assert( p->y.pTab!=0 );
      if( (j = p->iColumn)>=0 ){
        const char *zColl = sqlite3ColumnColl(&p->y.pTab->aCol[j]);
        pColl = sqlite3FindCollSeq(db, ENC(db), zColl, 0);
/* …（同文件无关代码省略）… */
  assert( v!=0 );
  assert( pTab!=0 );
  assert( iCol!=XN_EXPR );
  if( iCol<0 || iCol==pTab->iPKey ){
    sqlite3VdbeAddOp2(v, OP_Rowid, iTabCur, regOut);
    VdbeComment((v, "%s.rowid", pTab->zName));
