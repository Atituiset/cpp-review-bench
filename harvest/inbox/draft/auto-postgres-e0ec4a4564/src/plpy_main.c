// AUTO-DRAFT from postgres/postgres PR #bd0cec2a48000a30a7637aab8897ed1c6de707b0
	nargs = get_func_arg_info(tuple, &argtypes, &argnames, &argmodes);
	for (int i = 0; i < nargs; i++)
	{
		if (get_typtype(argtypes[i]) == TYPTYPE_PSEUDO)  // <<< BUG ANCHOR
		{
			if (argmodes &&
				(argmodes[i] == PROARGMODE_OUT ||
				 argmodes[i] == PROARGMODE_TABLE))
			{
				if (rettype == RECORDOID)
					 /* okay */ ;
				else
					ereport(ERROR,
							(errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
							 errmsg("PL/Python functions cannot return type %s",
									format_type_be(argtypes[i]))));
			}
			else
				ereport(ERROR,
						(errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
						 errmsg("PL/Python functions cannot accept type %s",
								format_type_be(argtypes[i]))));
		}
	}
