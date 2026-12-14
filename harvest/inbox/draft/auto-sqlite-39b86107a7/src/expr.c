// AUTO-DRAFT from sqlite/sqlite PR #8ddcf3bba14763536fdfc12e69fab4367f53e66a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
  }
  if( pExpr->op==TK_SUBTYPE ){
    /* A TK_SUBTYPE with a non-NULL pRight may return a subtype. */
    if( pExpr->pRight ){
      pWalker->eCode = 1;
      return WRC_Abort;
    }
    return WRC_Prune;
  }
  if( pExpr->op!=TK_FUNCTION && pExpr->op!=TK_AGG_FUNCTION ){
    return WRC_Prune;
