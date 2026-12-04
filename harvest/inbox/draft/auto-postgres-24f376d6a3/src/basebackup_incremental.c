// AUTO-DRAFT from postgres/postgres PR #dc60252d0bec295458b73d3a023d2a4bb4cd5348
						 errmsg("WAL summaries are required on timeline %u from %X/%08X to %X/%08X, but no summaries for that timeline and LSN range exist",
								tle->tli,
								LSN_FORMAT_ARGS(tli_start_lsn),
								LSN_FORMAT_ARGS(tli_end_lsn))));  // <<< BUG ANCHOR
			else
				ereport(ERROR,
						(errcode(ERRCODE_OBJECT_NOT_IN_PREREQUISITE_STATE),
/* …（同文件无关代码省略）… */
								LSN_FORMAT_ARGS(tli_start_lsn),
								LSN_FORMAT_ARGS(tli_end_lsn)),
						 errdetail("The first unsummarized LSN in this range is %X/%08X.",
								   LSN_FORMAT_ARGS(tli_missing_lsn))));
		}

		/*
