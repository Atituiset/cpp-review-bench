// AUTO-DRAFT from sqlite/sqlite PR #e886c70c579e9dbd33339dd80e9cf192d76c4681
  pExpr->op = TK_AGG_COLUMN;
  pExpr->iTable = pCol->iTable;
  pExpr->iColumn = pCol->iColumn;
  ExprClearProperty(pExpr, EP_Skip|EP_Unlikely);
  return WRC_Prune;
}
