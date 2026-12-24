// AUTO-DRAFT from postgres/postgres PR #230af8217c10aeefc770c0a452de2c567db37c7d
		 * value.
		 */
		if (isnull)
			PG_RETURN_NULL();

		/*
		 * per spec: If NT is less than or equal to 0 (zero), then an
/* …（同文件无关代码省略）… */
		}
	}

	context->rows_per_bucket++;
	if (context->boundary < context->rows_per_bucket)
	{
