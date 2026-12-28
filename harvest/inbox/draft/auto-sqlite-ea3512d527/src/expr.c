// AUTO-DRAFT from sqlite/sqlite PR #8aa7567448e41f0bc0a77d1578094ccbbabdbe28
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <time.h>
  // <<< BUG ANCHOR
        Expr *pNext  = p->pRight;
        /* The Expr.x union is never used at the same time as Expr.pRight */
        assert( !ExprUseXList(p) || p->x.pList==0 || p->pRight==0 );
        if( ExprUseXList(p) && p->x.pList!=0 && !db->mallocFailed ){
          int i;
          for(i=0; i<p->x.pList->nExpr; i++){
            if( ExprHasProperty(p->x.pList->a[i].pExpr, EP_Collate) ){
              pNext = p->x.pList->a[i].pExpr;
              break;
