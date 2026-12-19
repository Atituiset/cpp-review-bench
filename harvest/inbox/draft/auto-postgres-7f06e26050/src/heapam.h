// AUTO-DRAFT from postgres/postgres PR #d1381d4e8319432f94af13c903751c98893a67f5
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

typedef struct IndexScanHeapData
{
	/*
	 * Current heap buffer in scan (and its block number), if any.  NB: if
	 * xs_blk is not InvalidBlockNumber, we hold a pin in xs_cbuf.
	 */
	Buffer		xs_cbuf;
	BlockNumber xs_blk;

	Buffer		xs_vmbuffer;	/* visibility map buffer */
	int			xs_vm_items;	/* # items to resolve visibility info for */

	bool		xs_readonly;	/* scan is read-only? */

	uint16		xs_blkswitch_count; /* number of heap blocks fetched */
} IndexScanHeapData;
