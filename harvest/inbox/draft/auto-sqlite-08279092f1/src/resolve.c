// AUTO-DRAFT from sqlite/sqlite PR #5ec11564445fd174e46fb9d415c1dfa180852d55
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static SQLITE_NOINLINE void resolveSetExprSubtypeArg(ExprList *pList){
  int nn, ii;
  nn = pList ? pList->nExpr : 0;
  for(ii=0; ii<nn; ii++){
    Expr *pExpr = pList->a[ii].pExpr;
    while( 1 /*exit-by-break*/ ){
      ExprSetProperty(pExpr, EP_SubtArg);
      if( pExpr->op==TK_SELECT ){
        assert( ExprUseXSelect(pExpr) );
        assert( pExpr->x.pSelect!=0 );
        resolveSetExprSubtypeArg(pExpr->x.pSelect->pEList);
        break;
      }
      if( pExpr->op==TK_UPLUS ){
        pExpr = pExpr->pLeft;
        assert( pExpr!=0 );
      }else if( pExpr->op==TK_CASE ){
        assert( ExprUseXList(pExpr) );
        resolveSetExprSubtypeArg(pExpr->x.pList);
        break;
      }else{
        break;
      }
    }
  }
}
