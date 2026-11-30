// AUTO-DRAFT from postgres/postgres PR #ea39d58e4b8242ec5da211364b20ffd3d4000a51
	appendPQExpBuffer(delq, "DROP SUBSCRIPTION %s;\n",
					  qsubname);

	appendPQExpBuffer(query, "CREATE SUBSCRIPTION %s ",
					  qsubname);
	if (subinfo->subservername)
