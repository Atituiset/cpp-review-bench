// AUTO-DRAFT from sqlite/sqlite PR #b95bb0a82c5012f260946b043b1b1394f574ae34
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
        assert( pExpr->x.pList==pFJMatch );
        assert( pFJMatch->nExpr>0 );
        for(i=0; i<pFJMatch->nExpr; i++){
          assert( pFJMatch->a[i].pExpr->op==TK_COLUMN );
          sqlite3AuthRead(pParse,pFJMatch->a[i].pExpr,pSchema,pNC->pSrcList);
        }
      }else if( pExpr->op==TK_COLUMN || pExpr->op==TK_TRIGGER ){
        sqlite3AuthRead(pParse, pExpr, pSchema, pNC->pSrcList);
