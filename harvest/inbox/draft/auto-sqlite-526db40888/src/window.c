// AUTO-DRAFT from sqlite/sqlite PR #8ddcf3bba14763536fdfc12e69fab4367f53e66a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <string.h>
  // <<< BUG ANCHOR
typedef struct WindowRewrite WindowRewrite;
/* …（同文件无关代码省略）… */
static int windowSubColumn(
  Parse *pParse,
  struct WindowRewrite *p,
  Expr *pExpr,
  int bSubtype
){
  Expr *pDup;
  if( p->pSub ){
    int i;
    for(i=0; i<p->pSub->nExpr; i++){
      Expr *pE = p->pSub->a[i].pExpr;
      if( bSubtype ){
        if( pE->op!=TK_SUBTYPE ) continue;
        pE = pE->pLeft;
      }
      if( 0==sqlite3ExprCompare(0, pE, pExpr, -1) ) return i;
    }
  }
  pDup = sqlite3ExprDup(pParse->db, pExpr, 0);
  if( pDup && pDup->op==TK_AGG_FUNCTION ) pDup->op = TK_FUNCTION;
  if( bSubtype ) pDup = sqlite3PExpr(pParse, TK_SUBTYPE, pDup, 0);
  p->pSub = sqlite3ExprListAppend(pParse, p->pSub, pDup);
  return p->pSub ? p->pSub->nExpr-1 : -1;
}
/* …（同文件无关代码省略）… */
      iCol = windowSubColumn(pParse, p, pExpr, 0);
      if( bSubtype ) iSubCol = windowSubColumn(pParse, p, pExpr, 1);
      if( db->mallocFailed ) return WRC_Abort;
      if( p->pSub ){
        int f = pExpr->flags & (EP_Collate|EP_OuterON|EP_InnerON);
        int iJoin = pExpr->w.iJoin;

/* …（同文件无关代码省略）… */
          memcpy(pExpr, pNew, sizeof(Expr));
          sqlite3DbFree(db, pNew);
          pExpr->flags |= f;
          if( (f & (EP_OuterON|EP_InnerON)) ) pExpr->w.iJoin = iJoin;
          return WRC_Prune;
        }
      }
      if( pParse->db->mallocFailed ) return WRC_Abort;
      break;
    }
