// AUTO-DRAFT from postgres/postgres PR #7f81519ec3fc88ee650ddeb6344cba10327ad71b
		else if (c == '=')
		{
			/*
			 * end sequence
			 */
			if (!end)  // <<< BUG ANCHOR
			{
				if (pos == 2)
					end = 1;
/* …（同文件无关代码省略）… */
		else
			return PXE_PGP_CORRUPT_ARMOR;

		/*
		 * add it to buffer
		 */
