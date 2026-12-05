// AUTO-DRAFT from postgres/postgres PR #f4849f291551f80b68043425610a1eeab34e9644
	dst_ptr = dst = cell->old_dir;
	for (arg_ptr = arg; *arg_ptr; arg_ptr++)
	{
		if (dst_ptr - dst >= MAXPGPATH)  // <<< BUG ANCHOR
			pg_fatal("directory name too long");

		if (*arg_ptr == '\\' && *(arg_ptr + 1) == '=')
