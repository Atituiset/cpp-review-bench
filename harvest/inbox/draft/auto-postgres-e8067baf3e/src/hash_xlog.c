// AUTO-DRAFT from postgres/postgres PR #5fb7b34d541c397c014164b1467860a1384a5bca
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

			 */
			(void) XLogReadBufferForRedoExtended(record, 0, RBM_NORMAL, true, &bucketbuf);
		}

		action = XLogReadBufferForRedo(record, 1, &writebuf);
	}
/* …（同文件无关代码省略）… */
			 */
			(void) XLogReadBufferForRedoExtended(record, 0, RBM_NORMAL, true, &bucketbuf);
		}

		if (xldata->ntups > 0 || xldata->is_prev_bucket_same_wrt)
			action = XLogReadBufferForRedo(record, 1, &writebuf);
/* …（同文件无关代码省略）… */
			 */
			(void) XLogReadBufferForRedoExtended(record, 0, RBM_NORMAL, true, &bucketbuf);
		}

		action = XLogReadBufferForRedo(record, 1, &deletebuf);
	}
