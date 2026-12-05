// AUTO-DRAFT from sqlite/sqlite PR #107cbc8b41f546c696e2a30b86faa051f6eda3ef
  return 0x00;
}

/*
** Set the collating sequence for expression pExpr to be the collating
** sequence named by pToken.   Return a pointer to a new Expr node that
/* …（同文件无关代码省略）… */
#define GBOP_GROUPBY  0x01   /* The operand is a GROUP BY term */
#define GBOP_INEXACT  0x02   /* That GROUP BY term might be a number */
#define GBOP_NOAFF    0x04   /* That GROUP BY term has no affinity */
#define GBOP_TEXT     0x08   /* The operand has TEXT affinity */
/* …（同文件无关代码省略）… */
      m |= GBOP_GROUPBY;
      if( aff<=SQLITE_AFF_NONE ) m |= GBOP_NOAFF;
      if( aff!=SQLITE_AFF_TEXT && pOp->op!=TK_CONCAT ) m |= GBOP_INEXACT;
    }
    if( aff==SQLITE_AFF_TEXT ) m |= GBOP_TEXT;
  }
