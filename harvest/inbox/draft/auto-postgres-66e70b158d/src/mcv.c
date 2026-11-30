// AUTO-DRAFT from postgres/postgres PR #88771ce3c6a7af5d93c2d7865e4738c24689be4a
		if (IsA(clause, RestrictInfo))
			clause = (Node *) ((RestrictInfo *) clause)->clause;
  // <<< BUG ANCHOR
		/*
		 * Handle the various types of clauses - OpClause, NullTest and
		 * AND/OR/NOT
/* …（同文件无关代码省略）… */
			/* match the attribute to a dimension of the statistic */
			int			idx = bms_member_index(keys, var->varattno);

			Assert(var->vartype == BOOLOID);

			/*
			 * Walk through the MCV items and evaluate the current clause. We
