// AUTO-DRAFT from postgres/postgres PR #8f31a75c500116d8a0d8917bd2f4fdb109a170d2
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
void *
guc_malloc(int elevel, size_t size)
{
	void	   *data;

	data = MemoryContextAllocExtended(GUCMemoryContext, size,
									  MCXT_ALLOC_NO_OOM);
	if (unlikely(data == NULL))
		ereport(elevel,
				(errcode(ERRCODE_OUT_OF_MEMORY),
				 errmsg("out of memory")));
	return data;
}
/* …（同文件无关代码省略）… */
char *
guc_strdup(int elevel, const char *src)
{
	char	   *data;
	size_t		len = strlen(src) + 1;

	data = guc_malloc(elevel, len);
	if (likely(data != NULL))
		memcpy(data, src, len);
	return data;
}
/* …（同文件无关代码省略）… */
void
guc_free(void *ptr)
{
	/*
	 * Historically, GUC-related code has relied heavily on the ability to do
	 * free(NULL), so we allow that here even though pfree() doesn't.
	 */
	if (ptr != NULL)
	{
		/* This is to help catch old code that malloc's GUC data. */
		Assert(GetMemoryChunkContext(ptr) == GUCMemoryContext);
		pfree(ptr);
	}
}
/* …（同文件无关代码省略）… */
		 * encoding.
		 */
		conv = pg_server_to_client_noerror(val, strlen(val));
		if (conv == NULL)
			ereport(WARNING,
					(errcode(ERRCODE_UNTRANSLATABLE_CHARACTER),
					 errmsg("could not report value of parameter \"%s\" to the client",
							record->name),
					 errdetail("The value cannot be converted to client encoding \"%s\".",
							   pg_get_client_encoding_name())));
		else
		{
			pq_beginmessage(&msgbuf, PqMsg_ParameterStatus);
			pq_sendstring(&msgbuf, record->name);
/* …（同文件无关代码省略）… */
		}

		/*
		 * We need a long-lifespan copy.  If guc_strdup() fails due to OOM,
		 * we'll set last_reported to NULL and thereby possibly make a
		 * duplicate report later.
		 */
		guc_free(record->last_reported);
		record->last_reported = guc_strdup(LOG, val);
	}

	pfree(val);
