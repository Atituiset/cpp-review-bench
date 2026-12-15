// AUTO-DRAFT from postgres/postgres PR #63ff11a408febbc7c8a835bddbb2af2d07cac8f0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR

			/* Add GENERATED if needed */
			if (import_generated && attgenerated != NULL &&
				attgenerated[0] == ATTRIBUTE_GENERATED_STORED)
			{
				Assert(attdefault != NULL);
				appendStringInfo(&buf,
								 " GENERATED ALWAYS AS (%s) STORED",
								 attdefault);
			}

			/* Add NOT NULL if needed */
