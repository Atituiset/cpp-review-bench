// AUTO-DRAFT from postgres/postgres PR #b4f18db9746cd74f859bec90f823c18dda8a7063
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
		 io_context == IOCONTEXT_VACUUM))
		return false;

	if (bktype == B_AUTOVAC_LAUNCHER && io_context == IOCONTEXT_VACUUM)
		return false;

	if ((bktype == B_AUTOVAC_WORKER || bktype == B_AUTOVAC_LAUNCHER) &&
		io_context == IOCONTEXT_BULKWRITE)
		return false;

	/*
/* …（同文件无关代码省略）… */
	if (io_object == IOOBJECT_WAL &&
		(io_op == IOOP_READ || io_op == IOOP_HIT) &&
		(bktype == B_WAL_RECEIVER || bktype == B_BG_WRITER ||
		 bktype == B_AUTOVAC_LAUNCHER || bktype == B_AUTOVAC_WORKER ||
		 bktype == B_DATACHECKSUMSWORKER_LAUNCHER ||
		 bktype == B_DATACHECKSUMSWORKER_WORKER ||
		 bktype == B_WAL_WRITER))
