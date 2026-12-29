// AUTO-DRAFT from sqlite/sqlite PR #d702588c9c64e52ef61ca016a58c898cf0e53faf
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
  *ppSub = sRewrite.pSub;
}

/*
** Append a copy of each expression in expression-list pAppend to
** expression list pList. Return a pointer to the result list.
/* …（同文件无关代码省略）… */
static ExprList *exprListAppendList(
  Parse *pParse,          /* Parsing context */
  ExprList *pList,        /* List to which to append. Might be NULL */
  ExprList *pAppend,      /* List of values to append. Might be NULL */
  int bIntToNull
){
  if( pAppend ){
    int i;
    int nInit = pList ? pList->nExpr : 0;
    for(i=0; i<pAppend->nExpr; i++){
      sqlite3 *db = pParse->db;
      Expr *pDup = sqlite3ExprDup(db, pAppend->a[i].pExpr, 0);
      if( db->mallocFailed ){
        sqlite3ExprDelete(db, pDup);
        break;
      }
      if( bIntToNull ){
        int iDummy;
        Expr *pSub;
        pSub = sqlite3ExprSkipCollateAndLikely(pDup);
        if( sqlite3ExprIsInteger(pSub, &iDummy, 0, 0) ){
          pSub->op = TK_NULL;
          pSub->flags &= ~(EP_IntValue|EP_IsTrue|EP_IsFalse);
          pSub->u.zToken = 0;
        }
      }
      pList = sqlite3ExprListAppend(pParse, pList, pDup);
      if( pList ) pList->a[nInit+i].fg.sortFlags = pAppend->a[i].fg.sortFlags;
    }
  }
  return pList;
}
/* …（同文件无关代码省略）… */
    Select *pSub = 0;             /* The subquery */
    SrcList *pSrc = p->pSrc;
    Expr *pWhere = p->pWhere;
    ExprList *pGroupBy = 0;       /* GROUP BY clause for sub-query */
    Expr *pHaving = p->pHaving;
    ExprList *pSort = 0;

/* …（同文件无关代码省略）… */
      sqlite3WalkExprList(&w, p->pOrderBy);
    }

    /* Create the GROUP BY clause for the sub-select using exprListAppendList()
    ** so that integer constances are converted to NULL.  */
    pGroupBy = exprListAppendList(pParse, 0, p->pGroupBy, 1);
    sqlite3ExprListDelete(db, p->pGroupBy);

    p->pSrc = 0;
    p->pWhere = 0;
