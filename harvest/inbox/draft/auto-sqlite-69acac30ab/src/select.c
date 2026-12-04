// AUTO-DRAFT from sqlite/sqlite PR #4a3d077649979108487ad36a414f549ab06370ca
    }
    /* Do not ignore DISTINCT for an EXISTS subquery with an OFFSET clause.
    ** In this case the OFFSET must be applied after duplicates are discarded,
    ** so the DISTINCT is required. */
    if( pDest->eDest!=SRT_Exists
     || (ALWAYS(p->pLimit!=0) && p->pLimit->pRight==0)  // <<< BUG ANCHOR
      /* ^^^^^^-- because tag-202611101908 and SRT_Exists set nowhere else */
    ){
      p->selFlags &= ~(u32)SF_Distinct;
    }
