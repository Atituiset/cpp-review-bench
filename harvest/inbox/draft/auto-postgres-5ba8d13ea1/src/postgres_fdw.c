// AUTO-DRAFT from postgres/postgres PR #9084a08a20539f7c8f9ab70121cff4fc17b1be02
	if (PQresultStatus(res) != PGRES_TUPLES_OK)
		pgfdw_report_error(res, conn, sql);

	/*
	 * Extract cost numbers for topmost plan node.  Note we search for a left
	 * paren from the end of the line to avoid being confused by other uses of
/* …（同文件无关代码省略）… */
	if (PQresultStatus(res) != PGRES_TUPLES_OK)
		pgfdw_report_error(res, conn, buf.data);

	/* Process results */
	numrows = PQntuples(res);
	/* note: incrementation of i happens in inner loop's while() test */
