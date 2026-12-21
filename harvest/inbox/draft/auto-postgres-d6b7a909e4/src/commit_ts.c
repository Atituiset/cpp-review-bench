// AUTO-DRAFT from postgres/postgres PR #2e7abffd76c186eac4169cbdc37ad04bedeaa594
#define CommitTsCtl (&CommitTsSlruDesc)
/* …（同文件无关代码省略）… */
		pg_atomic_write_u64(&CommitTsCtl->shared->latest_page_number,
							trunc->pageno);

		SimpleLruTruncate(CommitTsCtl, trunc->pageno);
	}
	else
