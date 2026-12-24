// AUTO-DRAFT from postgres/postgres PR #5f5f42a37374b1256b1631b15e0ae6648cfdcc20
	dst_ptr = dst = tsmap->old_dir;
	for (arg_ptr = arg; *arg_ptr != '\0'; arg_ptr++)
	{
		if (dst_ptr - dst >= MAXPGPATH - 1)  // <<< BUG ANCHOR
			pg_fatal("directory name too long");

		if (*arg_ptr == '\\' && *(arg_ptr + 1) == '=')
			;					/* skip backslash escaping = */
		else if (*arg_ptr == '=' && (arg_ptr == arg || *(arg_ptr - 1) != '\\'))
/* …（同文件无关代码省略）… */
				dst = dst_ptr = tsmap->new_dir;
		}
		else
			*dst_ptr++ = *arg_ptr;
	}
	if (!tsmap->old_dir[0] || !tsmap->new_dir[0])
		pg_fatal("invalid tablespace mapping format \"%s\", must be \"OLDDIR=NEWDIR\"", arg);
