// AUTO-DRAFT from postgres/postgres PR #8d90516d76dc0e0ab570096936f0b7083cf76346
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
					data->pos = palloc_array(WordEntryPos, max_npos);
					data->allocated = true;
				}
				data->pos[data->npos++] = output_pos;
			}
			else
			{
