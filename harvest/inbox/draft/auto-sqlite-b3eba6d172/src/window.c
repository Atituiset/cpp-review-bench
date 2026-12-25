// AUTO-DRAFT from sqlite/sqlite PR #f267477e451cac63af1fe90666cc50dcb093b548
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
static int windowArgCount(Window *pWin){
  const ExprList *pList;
  assert( ExprUseXList(pWin->pOwner) );
  pList = pWin->pOwner->x.pList;
  return (pList ? pList->nExpr : 0);
}
/* …（同文件无关代码省略）… */
  Parse *pParse = p->pParse;
  Vdbe *v = sqlite3GetVdbe(pParse);
  Window *pWin;
  for(pWin=pMWin; pWin; pWin=pWin->pNextWin){
    FuncDef *pFunc = pWin->pWFunc;
    int regArg;
    int nArg = pWin->bExprArgs ? 0 : windowArgCount(pWin);
    int i;
    int addrIf = 0;
    int addrSkip = 0;
    int iSkip;

    assert( bInverse==0 || pWin->eStart!=TK_UNBOUNDED );

/* …（同文件无关代码省略）… */
        sqlite3VdbeAddOp4(v, OP_CollSeq, 0,0,0, (const char*)pColl, P4_COLLSEQ);
      }
      sqlite3MayAbort(pParse);
      iSkip = bInverse ? p->regSkipInv : p->regSkipStep;
      if( iSkip ){
        /* Rows that are in no frame must not reach xStep or xInverse. */
        addrSkip = sqlite3VdbeAddOp3(v, OP_IfPos, iSkip, 0, 1);
        VdbeCoverage(v);
      }
      sqlite3VdbeAddOp3(v, bInverse? OP_AggInverse : OP_AggStep,
/* …（同文件无关代码省略）… */

    if( addrIf ) sqlite3VdbeJumpHere(v, addrIf);
  }
}

/*
