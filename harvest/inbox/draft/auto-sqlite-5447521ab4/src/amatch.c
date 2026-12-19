// AUTO-DRAFT from sqlite/sqlite PR #99c8387f8c901d6950d2883209e5195253046db8
                      zBuf, zNext);
      }
      if( p->rIns<0 && p->rSub<0 ) break;
      zNext[i-1]++;  /* FIX ME */  // <<< BUG ANCHOR
    }
    sqlite3_reset(p->pVCheck);
