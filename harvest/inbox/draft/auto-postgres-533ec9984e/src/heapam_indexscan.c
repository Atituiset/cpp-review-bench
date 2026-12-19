// AUTO-DRAFT from postgres/postgres PR #d1381d4e8319432f94af13c903751c98893a67f5
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static pg_always_inline bool heapam_index_heap_fetch(IndexScanDesc scan,
													 IndexScanHeapData *hscan,
													 TupleTableSlot *slot,
													 bool amgetbatch,
													 bool index_only);
static pg_noinline bool heapam_index_only_heap_fetch(IndexScanDesc scan,
													 bool amgetbatch);
static pg_noinline void heapam_index_kill_item(IndexScanDesc scan,
/* …（同文件无关代码省略）… */
	/* Remember if scan is read-only */
	hscan->xs_readonly = (flags & SO_HINT_REL_READ_ONLY) != 0;

	/* Resolve which xs_getnext_slot implementation to use for this scan */
	if (scan->usebatchring)
	{
/* …（同文件无关代码省略）… */
	/*
	 * Deliberately avoid dropping pins now held in xs_cbuf and xs_vmbuffer.
	 * This saves cycles during certain tight nested loop joins (it can avoid
	 * repeated pinning and unpinning of the same buffer across rescans).
	 */
}

/* …（同文件无关代码省略）… */
		if (!index_only)
		{
			/* Plain index scan */
			if (!heapam_index_heap_fetch(scan, hscan, slot, amgetbatch, false))
				continue;		/* no visible tuple, try next index entry */
		}
		else
/* …（同文件无关代码省略）… */
 * because of HOT chains, although when using an MVCC snapshot it should be
 * impossible for more than one such tuple to exist.)
 *
 * Plain index scans have us store the tuple in their slot, and its buffer
 * stays pinned until a later call here (or heapam_index_scan_end) releases
 * it.  Index-only scans just need us to verify tuple visibility, so they pass
 * a NULL slot.
 *
 * When the TID's whole HOT chain turns out to be dead, we arrange for the
 * index AM to kill its entry for the TID before returning false.
 */
static pg_always_inline bool
heapam_index_heap_fetch(IndexScanDesc scan, IndexScanHeapData *hscan,
						TupleTableSlot *slot, bool amgetbatch, bool index_only)
{
	Relation	rel = scan->heapRelation;
	ItemPointer tid = &scan->xs_heaptid;
/* …（同文件无关代码省略）… */
		/* We're switching to a new heap block, so count it */
		hscan->xs_blkswitch_count++;

		if (BufferIsValid(hscan->xs_cbuf))
			ReleaseBuffer(hscan->xs_cbuf);

/* …（同文件无关代码省略）… */
			 */
			scan->xs_heap_continue = !scan->MVCCScan;

			ExecStoreBufferHeapTuple(heapTuple, slot, hscan->xs_cbuf);

			Assert(slot->tts_tableOid == RelationGetRelid(rel));
		}
/* …（同文件无关代码省略）… */
	return got_heap_tuple;
}

/*
 * Out-of-line heapam_index_heap_fetch wrapper for index-only scans.
 *
/* …（同文件无关代码省略）… */
static pg_noinline bool
heapam_index_only_heap_fetch(IndexScanDesc scan, bool amgetbatch)
{
	IndexScanHeapData *hscan = (IndexScanHeapData *) scan->xs_table_opaque;

	return heapam_index_heap_fetch(scan, hscan, NULL, amgetbatch, true);
}

/*
/* …（同文件无关代码省略）… */
static pg_noinline void
heapam_index_kill_item(IndexScanDesc scan, bool amgetbatch)
{
	if (scan->xactStartedInRecovery)
		return;

	if (amgetbatch)
		tableam_index_scanpos_killitem(scan);
	else						/* amgettuple */
	{
		/*
		 * Tell amgettuple-based index AM to kill its entry for that TID.  The
		 * next tableam_index_getnext_tid call will pass that along to the
		 * index AM, before unsetting the flag again.
		 */
		scan->kill_prior_tuple = true;
	}
}
