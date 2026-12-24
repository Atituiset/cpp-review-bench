// AUTO-DRAFT from postgres/postgres PR #d476dbc6303fd5df2b3daf57d8d78cc1c51c7b14
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
		return false;

	/*
	 * In core Postgres, only regular backends, WAL Sender processes executing
	 * queries and standalone backends (single-user mode) will use local
	 * buffers and operate on temporary relations. Parallel workers will not
	 * use local buffers (see InitLocalBuffers()); however, extensions
	 * leveraging background workers have no such limitation, so track IO on
	 * IOOBJECT_TEMP_RELATION for BackendType B_BG_WORKER.
	 */
	no_temp_rel = bktype == B_AUTOVAC_LAUNCHER || bktype == B_BG_WRITER ||
		bktype == B_CHECKPOINTER || bktype == B_AUTOVAC_WORKER ||
		bktype == B_STARTUP ||
		bktype == B_WAL_SUMMARIZER || bktype == B_WAL_WRITER ||
		bktype == B_WAL_RECEIVER;
