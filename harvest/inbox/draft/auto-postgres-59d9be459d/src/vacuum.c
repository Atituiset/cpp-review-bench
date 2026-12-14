// AUTO-DRAFT from postgres/postgres PR #1b7e95c5d76d4945cb60d1697a3a0846e52e35ce
		 * returned by find_all_inheritors() includes the passed-in OID, so we
		 * have to skip that.  There's no point in taking locks on the
		 * individual partitions or child tables yet, and doing so would just
		 * add unnecessary deadlock risk.  For this last reason, we do not yet
		 * check the ownership of the partitions/tables, which get added to
		 * the list to process.  Ownership will be checked later on anyway.
		 */
		if (include_children)
		{
/* …（同文件无关代码省略）… */
			foreach(part_lc, part_oids)
			{
				Oid			part_oid = lfirst_oid(part_lc);

				if (part_oid == relid)
					continue;	/* ignore original table */

				/*
				 * We omit a RangeVar since it wouldn't be appropriate to
				 * complain about failure to open one of these relations
