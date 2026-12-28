// AUTO-DRAFT from sqlite/sqlite PR #78f6968331fc1d676b520d06da11aa3cb75f4150
    Select *pSub = 0;             /* The subquery */
    SrcList *pSrc = p->pSrc;
    Expr *pWhere = p->pWhere;
    ExprList *pGroupBy = p->pGroupBy;  // <<< BUG ANCHOR
    Expr *pHaving = p->pHaving;
    ExprList *pSort = 0;

/* …（同文件无关代码省略）… */
      sqlite3WalkExprList(&w, p->pOrderBy);
    }

    p->pSrc = 0;
    p->pWhere = 0;
    p->pGroupBy = 0;
