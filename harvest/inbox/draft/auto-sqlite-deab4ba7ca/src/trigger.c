// AUTO-DRAFT from sqlite/sqlite PR #aa57340633b57ef50363265dcc314fa3143a7b59
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
*/
static int returningFindIgnored(Walker *pWalker, Expr *pExpr){
  if( pExpr->op==TK_NULL
   && !ExprHasProperty(pExpr, EP_TokenOnly|EP_Reduced)
   && pExpr->iTable==pWalker->u.aiCol[0]
   && ExprUseYTab(pExpr)
   && pExpr->y.pTab!=0
/* …（同文件无关代码省略）… */
** column marked by returningFindIgnored() to a NULL.
*/
static int returningNullIgnored(Walker *pWalker, Expr *pExpr){
  if( pExpr->op==TK_REGISTER && pExpr->op2==TK_COLUMN ){
    assert( ExprUseYTab(pExpr) );
    assert( pExpr->y.pTab!=0 );
    assert( pExpr->iColumn>=-1 && pExpr->iColumn<pExpr->y.pTab->nCol );
    if( pWalker->u.aiCol[pExpr->iColumn+2] ) pExpr->op = TK_NULL;
  }
  return WRC_Continue;
}
