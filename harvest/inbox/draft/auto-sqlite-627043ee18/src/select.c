// AUTO-DRAFT from sqlite/sqlite PR #8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
      testcase( eDest==SRT_Output );
      assert( eDest==SRT_Set || eDest==SRT_Mem
           || eDest==SRT_Coroutine || eDest==SRT_Output
           || eDest==SRT_Upfrom );
    }
    sRowLoadInfo.regResult = regResult;
    sRowLoadInfo.ecelFlags = ecelFlags;
/* …（同文件无关代码省略）… */
    */
    default: {
      assert( eDest==SRT_Discard );
      break;
    }
#endif
/* …（同文件无关代码省略）… */
      }
      break;
    }
    default: {
      assert( eDest==SRT_Output || eDest==SRT_Coroutine );
      testcase( eDest==SRT_Output );
/* …（同文件无关代码省略）… */
  assert( p->pOrderBy==0 || pDest->eDest!=SRT_DistQueue );
  assert( p->pOrderBy==0 || pDest->eDest!=SRT_Queue );
  if( IgnorableDistinct(pDest) ){
    assert(pDest->eDest==SRT_Exists     || pDest->eDest==SRT_Discard ||
           pDest->eDest==SRT_DistQueue  || pDest->eDest==SRT_DistFifo );
    /* All of these destinations are also able to ignore the ORDER BY clause */
    if( p->pOrderBy ){
/* …（同文件无关代码省略）… */
    }
    /* Do not ignore DISTINCT for an EXISTS subquery with an OFFSET clause.
    ** In this case the OFFSET must be applied after duplicates are discarded,
    ** so the DISTINCT is required.  Likewise, do not ignore DISTINCT for a
    ** trigger step (SRT_Discard) with a LIMIT, since the DISTINCT then
    ** determines which rows are computed, and computing a row can have
    ** side effects such as RAISE(). */
    if( (pDest->eDest!=SRT_Exists
       || (ALWAYS(p->pLimit!=0) && p->pLimit->pRight==0))
        /* ^^^^^^-- because tag-202611101908 and SRT_Exists set nowhere else */
     && (pDest->eDest!=SRT_Discard || p->pLimit==0)
    ){
      p->selFlags &= ~(u32)SF_Distinct;
    }
