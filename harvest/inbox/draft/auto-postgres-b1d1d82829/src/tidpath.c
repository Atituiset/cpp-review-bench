// AUTO-DRAFT from postgres/postgres PR #76a61ad420534dbf09aa19d0807b09bf6434925e
		if (!join_clause_is_movable_to(rinfo, rel))
			continue;

		/* OK, make list of clauses for this path */
		tidquals = list_make1(rinfo);
