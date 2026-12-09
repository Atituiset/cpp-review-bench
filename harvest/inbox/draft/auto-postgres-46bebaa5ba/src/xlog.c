// AUTO-DRAFT from postgres/postgres PR #5fb7b34d541c397c014164b1467860a1384a5bca
			{
				if (info == XLOG_FPI)
					elog(ERROR, "XLOG_FPI record did not contain a full-page image");
				continue;
			}
