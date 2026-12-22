// AUTO-DRAFT from postgres/postgres PR #f2294f88dc0b0395c41affb2323d373ca18e3111
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
  // <<< BUG ANCHOR
#define BufHdrGetBlock(bufHdr)	((Block) (BufferBlocks + ((Size) (bufHdr)->buf_id) * BLCKSZ))
#define BufferGetLSN(bufHdr)	(PageGetLSN(BufHdrGetBlock(bufHdr)))
/* …（同文件无关代码省略）… */
typedef struct PrivateRefCountData
{
	/*
	 * How many times has the buffer been pinned by this backend.
	 */
	int32		refcount;

	/*
	 * Is the buffer locked by this backend? BUFFER_LOCK_UNLOCK indicates that
	 * the buffer is not locked.
	 */
	BufferLockMode lockmode;
} PrivateRefCountData;
/* …（同文件无关代码省略）… */
typedef struct PrivateRefCountEntry
{
	/*
	 * Note that this needs to be same as the entry's corresponding
	 * PrivateRefCountArrayKeys[i], if the entry is stored in the array. We
	 * store it in both places as this is used for the hashtable key and
	 * because it is more convenient (passing around a PrivateRefCountEntry
	 * suffices to identify the buffer) and faster (checking the keys array is
	 * faster when checking many entries, checking the entry is faster if just
	 * checking a single entry).
	 */
	Buffer		buffer;

	char		status;

	PrivateRefCountData data;
} PrivateRefCountEntry;
/* …（同文件无关代码省略）… */
#define REFCOUNT_ARRAY_ENTRIES 8
/* …（同文件无关代码省略）… */
static void
ReservePrivateRefCountEntry(void)
{
	/* Already reserved (or freed), nothing to do */
	if (ReservedRefCountSlot != -1)
		return;

	/*
	 * First search for a free entry the array, that'll be sufficient in the
	 * majority of cases.
	 */
	{
		int			i;

		for (i = 0; i < REFCOUNT_ARRAY_ENTRIES; i++)
		{
			if (PrivateRefCountArrayKeys[i] == InvalidBuffer)
			{
				ReservedRefCountSlot = i;

				/*
				 * We could return immediately, but iterating till the end of
				 * the array allows compiler-autovectorization.
				 */
			}
		}

		if (ReservedRefCountSlot != -1)
			return;
	}

	/*
	 * No luck. All array entries are full. Move one array entry into the hash
	 * table.
	 */
	{
		/*
		 * Move entry from the current clock position in the array into the
		 * hashtable. Use that slot.
		 */
		int			victim_slot;
		PrivateRefCountEntry *victim_entry;
		PrivateRefCountEntry *hashent;
		bool		found;

		/* select victim slot */
		victim_slot = PrivateRefCountClock++ % REFCOUNT_ARRAY_ENTRIES;
		victim_entry = &PrivateRefCountArray[victim_slot];
		ReservedRefCountSlot = victim_slot;

		/* Better be used, otherwise we shouldn't get here. */
		Assert(PrivateRefCountArrayKeys[victim_slot] != InvalidBuffer);
		Assert(PrivateRefCountArray[victim_slot].buffer != InvalidBuffer);
		Assert(PrivateRefCountArrayKeys[victim_slot] == PrivateRefCountArray[victim_slot].buffer);

		/* enter victim array entry into hashtable */
		hashent = refcount_insert(PrivateRefCountHash,
								  PrivateRefCountArrayKeys[victim_slot],
								  &found);
		Assert(!found);
		/* move data from the entry in the array to the hash entry */
		hashent->data = victim_entry->data;

		/* clear the now free array slot */
		PrivateRefCountArrayKeys[victim_slot] = InvalidBuffer;
		victim_entry->buffer = InvalidBuffer;

		/* clear the whole data member, just for future proofing */
		memset(&victim_entry->data, 0, sizeof(victim_entry->data));
		victim_entry->data.refcount = 0;
		victim_entry->data.lockmode = BUFFER_LOCK_UNLOCK;

		PrivateRefCountOverflowed++;
	}
}
/* …（同文件无关代码省略）… */
static pg_noinline PrivateRefCountEntry *
GetPrivateRefCountEntrySlow(Buffer buffer, bool do_move)
{
	PrivateRefCountEntry *res;
	int			match = -1;
	int			i;

	/*
	 * First search for references in the array, that'll be sufficient in the
	 * majority of cases.
	 */
	for (i = 0; i < REFCOUNT_ARRAY_ENTRIES; i++)
	{
		if (PrivateRefCountArrayKeys[i] == buffer)
		{
			match = i;
			/* see ReservePrivateRefCountEntry() for why we don't return */
		}
	}

	if (likely(match != -1))
	{
		/* update cache for the next lookup */
		PrivateRefCountEntryLast = match;

		return &PrivateRefCountArray[match];
	}

	/*
	 * By here we know that the buffer, if already pinned, isn't residing in
	 * the array.
	 *
	 * Only look up the buffer in the hashtable if we've previously overflowed
	 * into it.
	 */
	if (PrivateRefCountOverflowed == 0)
		return NULL;

	res = refcount_lookup(PrivateRefCountHash, buffer);

	if (res == NULL)
		return NULL;
	else if (!do_move)
	{
		/* caller doesn't want us to move the hash entry into the array */
		return res;
	}
	else
	{
		/* move buffer from hashtable into the free array slot */
		PrivateRefCountEntry *free;
		PrivateRefCountData data;

		/* Save data and delete from hashtable while res is still valid */
		data = res->data;
		refcount_delete_item(PrivateRefCountHash, res);
		Assert(PrivateRefCountOverflowed > 0);
		PrivateRefCountOverflowed--;

		/* Ensure there's a free array slot */
		ReservePrivateRefCountEntry();

		/* Use up the reserved slot */
		Assert(ReservedRefCountSlot != -1);
		free = &PrivateRefCountArray[ReservedRefCountSlot];
		Assert(PrivateRefCountArrayKeys[ReservedRefCountSlot] == free->buffer);
		Assert(free->buffer == InvalidBuffer);

		/* and fill it */
		free->buffer = buffer;
		free->data = data;
		PrivateRefCountArrayKeys[ReservedRefCountSlot] = buffer;
		/* update cache for the next lookup */
		PrivateRefCountEntryLast = ReservedRefCountSlot;

		ReservedRefCountSlot = -1;

		return free;
	}
}
/* …（同文件无关代码省略）… */
static inline PrivateRefCountEntry *
GetPrivateRefCountEntry(Buffer buffer, bool do_move)
{
	Assert(BufferIsValid(buffer));
	Assert(!BufferIsLocal(buffer));

	/*
	 * It's very common to look up the same buffer repeatedly. To make that
	 * fast, we have a one-entry cache.
	 *
	 * In contrast to the loop in GetPrivateRefCountEntrySlow(), here it
	 * faster to check PrivateRefCountArray[].buffer, as in the case of a hit
	 * fewer addresses are computed and fewer cachelines are accessed. Whereas
	 * in GetPrivateRefCountEntrySlow()'s case, checking
	 * PrivateRefCountArrayKeys saves a lot of memory accesses.
	 */
	if (likely(PrivateRefCountEntryLast != -1) &&
		likely(PrivateRefCountArray[PrivateRefCountEntryLast].buffer == buffer))
	{
		return &PrivateRefCountArray[PrivateRefCountEntryLast];
	}

	/*
	 * The code for the cached lookup is small enough to be worth inlining
	 * into the caller. In the miss case however, that empirically doesn't
	 * seem worth it.
	 */
	return GetPrivateRefCountEntrySlow(buffer, do_move);
}
/* …（同文件无关代码省略）… */

		/* OK, do the I/O */
		FlushBuffer(buf_hdr, NULL, IOOBJECT_RELATION, io_context);
		LockBuffer(buf, BUFFER_LOCK_UNLOCK);

		ScheduleBufferTagForWriteback(&BackendWritebackContext, io_context,
									  &buf_hdr->tag);
/* …（同文件无关代码省略）… */
static void
WakePinCountWaiter(BufferDesc *buf)
{
	/*
	 * Acquire the buffer header lock, re-check that there's a waiter. Another
	 * backend could have unpinned this buffer, and already woken up the
	 * waiter.
	 *
	 * There's no danger of the buffer being replaced after we unpinned it
	 * above, as it's pinned by the waiter. The waiter removes
	 * BM_PIN_COUNT_WAITER if it stops waiting for a reason other than this
	 * backend waking it up.
	 */
	uint64		buf_state = LockBufHdr(buf);

	if ((buf_state & BM_PIN_COUNT_WAITER) &&
		BUF_STATE_GET_REFCOUNT(buf_state) == 1)
	{
		/* we just released the last pin other than the waiter's */
		int			wait_backend_pgprocno = buf->wait_backend_pgprocno;

		UnlockBufHdrExt(buf, buf_state,
						0, BM_PIN_COUNT_WAITER,
						0);
		ProcSendSignal(wait_backend_pgprocno);
	}
	else
		UnlockBufHdr(buf);
}
/* …（同文件无关代码省略）… */
static void
FlushBuffer(BufferDesc *buf, SMgrRelation reln, IOObject io_object,
			IOContext io_context)
{
	XLogRecPtr	recptr;
	ErrorContextCallback errcallback;
	instr_time	io_start;
	Block		bufBlock;

	Assert(BufferLockHeldByMeInMode(buf, BUFFER_LOCK_EXCLUSIVE) ||
		   BufferLockHeldByMeInMode(buf, BUFFER_LOCK_SHARE_EXCLUSIVE));

	/*
	 * Try to start an I/O operation.  If StartBufferIO returns false, then
	 * someone else flushed the buffer before we could, so we need not do
	 * anything.
	 */
	if (StartSharedBufferIO(buf, false, true, NULL) == BUFFER_IO_ALREADY_DONE)
		return;

	/* Setup error traceback support for ereport() */
	errcallback.callback = shared_buffer_write_error_callback;
	errcallback.arg = buf;
	errcallback.previous = error_context_stack;
	error_context_stack = &errcallback;

	/* Find smgr relation for buffer */
	if (reln == NULL)
		reln = smgropen(BufTagGetRelFileLocator(&buf->tag), INVALID_PROC_NUMBER);

	TRACE_POSTGRESQL_BUFFER_FLUSH_START(BufTagGetForkNum(&buf->tag),
										buf->tag.blockNum,
										reln->smgr_rlocator.locator.spcOid,
										reln->smgr_rlocator.locator.dbOid,
										reln->smgr_rlocator.locator.relNumber);

	/*
	 * As we hold at least a share-exclusive lock on the buffer, the LSN
	 * cannot change during the flush (and thus can't be torn).
	 */
	recptr = BufferGetLSN(buf);

	/*
	 * Force XLOG flush up to buffer's LSN.  This implements the basic WAL
	 * rule that log updates must hit disk before any of the data-file changes
	 * they describe do.
	 *
	 * However, this rule does not apply to unlogged relations, which will be
	 * lost after a crash anyway.  Most unlogged relation pages do not bear
	 * LSNs since we never emit WAL records for them, and therefore flushing
	 * up through the buffer LSN would be useless, but harmless.  However,
	 * some index AMs use LSNs internally to detect concurrent page
	 * modifications, and therefore unlogged index pages bear "fake" LSNs
	 * generated by XLogGetFakeLSN.  It is unlikely but possible that the fake
	 * LSN counter could advance past the WAL insertion point; and if it did
	 * happen, attempting to flush WAL through that location would fail, with
	 * disastrous system-wide consequences.  To make sure that can't happen,
	 * skip the flush if the buffer isn't permanent.
	 */
	if (pg_atomic_read_u64(&buf->state) & BM_PERMANENT)
		XLogFlush(recptr);

	/*
	 * Now it's safe to write the buffer to disk. Note that no one else should
	 * have been able to write it, while we were busy with log flushing,
	 * because we got the exclusive right to perform I/O by setting the
	 * BM_IO_IN_PROGRESS bit.
	 */
	bufBlock = BufHdrGetBlock(buf);

	/* Update page checksum if desired. */
	PageSetChecksum((Page) bufBlock, buf->tag.blockNum);

	io_start = pgstat_prepare_io_time(track_io_timing);

	smgrwrite(reln,
			  BufTagGetForkNum(&buf->tag),
			  buf->tag.blockNum,
			  bufBlock,
			  false);

	/*
	 * When a strategy is in use, only flushes of dirty buffers already in the
	 * strategy ring are counted as strategy writes (IOCONTEXT
	 * [BULKREAD|BULKWRITE|VACUUM] IOOP_WRITE) for the purpose of IO
	 * statistics tracking.
	 *
	 * If a shared buffer initially added to the ring must be flushed before
	 * being used, this is counted as an IOCONTEXT_NORMAL IOOP_WRITE.
	 *
	 * If a shared buffer which was added to the ring later because the
	 * current strategy buffer is pinned or in use or because all strategy
	 * buffers were dirty and rejected (for BAS_BULKREAD operations only)
	 * requires flushing, this is counted as an IOCONTEXT_NORMAL IOOP_WRITE
	 * (from_ring will be false).
	 *
	 * When a strategy is not in use, the write can only be a "regular" write
	 * of a dirty shared buffer (IOCONTEXT_NORMAL IOOP_WRITE).
	 */
	pgstat_count_io_op_time(io_object, io_context,
							IOOP_WRITE, io_start, 1, BLCKSZ);

	pgBufferUsage.shared_blks_written++;

	/*
	 * Mark the buffer as clean and end the BM_IO_IN_PROGRESS state.
	 */
	TerminateBufferIO(buf, true, 0, true, false);

	TRACE_POSTGRESQL_BUFFER_FLUSH_DONE(BufTagGetForkNum(&buf->tag),
									   buf->tag.blockNum,
									   reln->smgr_rlocator.locator.spcOid,
									   reln->smgr_rlocator.locator.dbOid,
									   reln->smgr_rlocator.locator.relNumber);

	/* Pop the error context stack */
	error_context_stack = errcallback.previous;
}
/* …（同文件无关代码省略）… */
static bool
BufferLockHeldByMeInMode(BufferDesc *buf_hdr, BufferLockMode mode)
{
	PrivateRefCountEntry *entry =
		GetPrivateRefCountEntry(BufferDescriptorGetBuffer(buf_hdr), false);

	if (!entry)
		return false;
	else
		return entry->data.lockmode == mode;
}
/* …（同文件无关代码省略）… */
		if (buf_state & BM_PIN_COUNT_WAITER)
		{
			UnlockBufHdr(bufHdr);
			LockBuffer(buffer, BUFFER_LOCK_UNLOCK);
			elog(ERROR, "multiple backends attempting to wait for pincount 1");
		}
		bufHdr->wait_backend_pgprocno = MyProcNumber;
/* …（同文件无关代码省略）… */
		}

		UnlockBufHdr(bufHdr);
		LockBuffer(buffer, BUFFER_LOCK_UNLOCK);

		/* Wait to be signaled by UnpinBuffer() */
		if (InHotStandby)
/* …（同文件无关代码省略）… */

	/* Failed, so release the lock */
	UnlockBufHdr(bufHdr);
	LockBuffer(buffer, BUFFER_LOCK_UNLOCK);
	return false;
}

/* …（同文件无关代码省略）… */
static void
WaitIO(BufferDesc *buf)
{
	ConditionVariable *cv = BufferDescriptorGetIOCV(buf);

	/*
	 * Should never end up here with unsubmitted IO, as no AIO unaware code
	 * may be used while in batch mode and AIO aware code needs to have
	 * submitted all staged IO to avoid deadlocks & slowness.
	 */
	Assert(!pgaio_have_staged());

	ConditionVariablePrepareToSleep(cv);
	for (;;)
	{
		uint64		buf_state;
		PgAioWaitRef iow;

		/*
		 * It may not be necessary to acquire the spinlock to check the flag
		 * here, but since this test is essential for correctness, we'd better
		 * play it safe.
		 */
		buf_state = LockBufHdr(buf);

		/*
		 * Copy the wait reference while holding the spinlock. This protects
		 * against a concurrent TerminateBufferIO() in another backend from
		 * clearing the wref while it's being read.
		 */
		iow = buf->io_wref;
		UnlockBufHdr(buf);

		/* no IO in progress, we don't need to wait */
		if (!(buf_state & BM_IO_IN_PROGRESS))
			break;

		/*
		 * The buffer has asynchronous IO in progress, wait for it to
		 * complete.
		 */
		if (pgaio_wref_valid(&iow))
		{
			pgaio_wref_wait(&iow);

			/*
			 * The AIO subsystem internally uses condition variables and thus
			 * might remove this backend from the BufferDesc's CV. While that
			 * wouldn't cause a correctness issue (the first CV sleep just
			 * immediately returns if not already registered), it seems worth
			 * avoiding unnecessary loop iterations, given that we take care
			 * to do so at the start of the function.
			 */
			ConditionVariablePrepareToSleep(cv);
			continue;
		}

		/* wait on BufferDesc->cv, e.g. for concurrent synchronous IO */
		ConditionVariableSleep(cv, WAIT_EVENT_BUFFER_IO);
	}
	ConditionVariableCancelSleep();
}
/* …（同文件无关代码省略）… */
StartBufferIOResult
StartSharedBufferIO(BufferDesc *buf, bool forInput, bool wait, PgAioWaitRef *io_wref)
{
	uint64		buf_state;

	ResourceOwnerEnlarge(CurrentResourceOwner);

	for (;;)
	{
		buf_state = LockBufHdr(buf);

		if (!(buf_state & BM_IO_IN_PROGRESS))
			break;

		/* Join the existing IO */
		if (io_wref != NULL && pgaio_wref_valid(&buf->io_wref))
		{
			*io_wref = buf->io_wref;
			UnlockBufHdr(buf);

			return BUFFER_IO_IN_PROGRESS;
		}
		else if (!wait)
		{
			UnlockBufHdr(buf);
			return BUFFER_IO_IN_PROGRESS;
		}
		else
		{
			/*
			 * With wait = true, we always have to wait if the caller has
			 * passed io_wref = NULL.
			 *
			 * Even with io_wref != NULL, we have to wait if the buffer's wait
			 * ref is not valid but the IO is in progress, someone else
			 * started IO but hasn't set the wait ref yet. We have no choice
			 * but to wait until the IO completes.
			 */
			UnlockBufHdr(buf);

			/*
			 * If this backend currently has staged IO, submit it before
			 * waiting for in-progress IO, to avoid potential deadlocks and
			 * unnecessary delays.
			 */
			pgaio_submit_staged();

			WaitIO(buf);
		}
	}

	/* Once we get here, there is definitely no I/O active on this buffer */

	/* Check if someone else already did the I/O */
	if (forInput ? (buf_state & BM_VALID) : !(buf_state & BM_DIRTY))
	{
		UnlockBufHdr(buf);
		return BUFFER_IO_ALREADY_DONE;
	}

	/*
	 * No IO in progress and not already done; we will start IO. It's possible
	 * that the IO was in progress but we're not done, because the IO errored
	 * out. We'll do the IO ourselves.
	 */
	UnlockBufHdrExt(buf, buf_state,
					BM_IO_IN_PROGRESS, 0,
					0);

	ResourceOwnerRememberBufferIO(CurrentResourceOwner,
								  BufferDescriptorGetBuffer(buf));

	return BUFFER_IO_READY_FOR_IO;
}
/* …（同文件无关代码省略）… */
void
TerminateBufferIO(BufferDesc *buf, bool clear_dirty, uint64 set_flag_bits,
				  bool forget_owner, bool release_aio)
{
	uint64		buf_state;
	uint64		unset_flag_bits = 0;
	int			refcount_change = 0;

	buf_state = LockBufHdr(buf);

	Assert(buf_state & BM_IO_IN_PROGRESS);
	unset_flag_bits |= BM_IO_IN_PROGRESS;

	/* Clear earlier errors, if this IO failed, it'll be marked again */
	unset_flag_bits |= BM_IO_ERROR;

	if (clear_dirty)
		unset_flag_bits |= BM_DIRTY | BM_CHECKPOINT_NEEDED;

	if (release_aio)
	{
		/* release ownership by the AIO subsystem */
		Assert(BUF_STATE_GET_REFCOUNT(buf_state) > 0);
		refcount_change = -1;
		pgaio_wref_clear(&buf->io_wref);
	}

	buf_state = UnlockBufHdrExt(buf, buf_state,
								set_flag_bits, unset_flag_bits,
								refcount_change);

	if (forget_owner)
		ResourceOwnerForgetBufferIO(CurrentResourceOwner,
									BufferDescriptorGetBuffer(buf));

	ConditionVariableBroadcast(BufferDescriptorGetIOCV(buf));

	/*
	 * Support LockBufferForCleanup()
	 *
	 * We may have just released the last pin other than the waiter's. In most
	 * cases, this backend holds another pin on the buffer. But, if, for
	 * example, this backend is completing an IO issued by another backend, it
	 * may be time to wake the waiter.
	 */
	if (release_aio && (buf_state & BM_PIN_COUNT_WAITER))
		WakePinCountWaiter(buf);
}
/* …（同文件无关代码省略）… */
static void
shared_buffer_write_error_callback(void *arg)
{
	BufferDesc *bufHdr = (BufferDesc *) arg;

	/* Buffer is pinned, so we can read the tag without locking the spinlock */
	if (bufHdr != NULL)
		errcontext("writing block %u of relation \"%s\"",
				   bufHdr->tag.blockNum,
				   relpathperm(BufTagGetRelFileLocator(&bufHdr->tag),
							   BufTagGetForkNum(&bufHdr->tag)).str);
}
/* …（同文件无关代码省略）… */
uint64
LockBufHdr(BufferDesc *desc)
{
	uint64		old_buf_state;

	Assert(!BufferIsLocal(BufferDescriptorGetBuffer(desc)));

	while (true)
	{
		/*
		 * Always try once to acquire the lock directly, without setting up
		 * the spin-delay infrastructure. The work necessary for that shows up
		 * in profiles and is rarely necessary.
		 */
		old_buf_state = pg_atomic_fetch_or_u64(&desc->state, BM_LOCKED);
		if (likely(!(old_buf_state & BM_LOCKED)))
			break;				/* got lock */

		/* and then spin without atomic operations until lock is released */
		{
			SpinDelayStatus delayStatus;

			init_local_spin_delay(&delayStatus);

			while (old_buf_state & BM_LOCKED)
			{
				perform_spin_delay(&delayStatus);
				old_buf_state = pg_atomic_read_u64(&desc->state);
			}
			finish_spin_delay(&delayStatus);
		}

		/*
		 * Retry. The lock might obviously already be re-acquired by the time
		 * we're attempting to get it again.
		 */
	}

	return old_buf_state | BM_LOCKED;
}
/* …（同文件无关代码省略）… */
void
ScheduleBufferTagForWriteback(WritebackContext *wb_context, IOContext io_context,
							  BufferTag *tag)
{
	PendingWriteback *pending;

	/*
	 * As pg_flush_data() doesn't do anything with fsync disabled, there's no
	 * point in tracking in that case.
	 */
	if (io_direct_flags & IO_DIRECT_DATA ||
		!enableFsync)
		return;

	/*
	 * Add buffer to the pending writeback array, unless writeback control is
	 * disabled.
	 */
	if (*wb_context->max_pending > 0)
	{
		Assert(*wb_context->max_pending <= WRITEBACK_MAX_PENDING_FLUSHES);

		pending = &wb_context->pending_writebacks[wb_context->nr_pending++];

		pending->tag = *tag;
	}

	/*
	 * Perform pending flushes if the writeback limit is exceeded. This
	 * includes the case where previously an item has been added, but control
	 * is now disabled.
	 */
	if (wb_context->nr_pending >= *wb_context->max_pending)
		IssuePendingWritebacks(wb_context, io_context);
}
/* …（同文件无关代码省略）… */
void
IssuePendingWritebacks(WritebackContext *wb_context, IOContext io_context)
{
	instr_time	io_start;
	int			i;

	if (wb_context->nr_pending == 0)
		return;

	/*
	 * Executing the writes in-order can make them a lot faster, and allows to
	 * merge writeback requests to consecutive blocks into larger writebacks.
	 */
	sort_pending_writebacks(wb_context->pending_writebacks,
							wb_context->nr_pending);

	io_start = pgstat_prepare_io_time(track_io_timing);

	/*
	 * Coalesce neighbouring writes, but nothing else. For that we iterate
	 * through the, now sorted, array of pending flushes, and look forward to
	 * find all neighbouring (or identical) writes.
	 */
	for (i = 0; i < wb_context->nr_pending; i++)
	{
		PendingWriteback *cur;
		PendingWriteback *next;
		SMgrRelation reln;
		int			ahead;
		BufferTag	tag;
		RelFileLocator currlocator;
		Size		nblocks = 1;

		cur = &wb_context->pending_writebacks[i];
		tag = cur->tag;
		currlocator = BufTagGetRelFileLocator(&tag);

		/*
		 * Peek ahead, into following writeback requests, to see if they can
		 * be combined with the current one.
		 */
		for (ahead = 0; i + ahead + 1 < wb_context->nr_pending; ahead++)
		{

			next = &wb_context->pending_writebacks[i + ahead + 1];

			/* different file, stop */
			if (!RelFileLocatorEquals(currlocator,
									  BufTagGetRelFileLocator(&next->tag)) ||
				BufTagGetForkNum(&cur->tag) != BufTagGetForkNum(&next->tag))
				break;

			/* ok, block queued twice, skip */
			if (cur->tag.blockNum == next->tag.blockNum)
				continue;

			/* only merge consecutive writes */
			if (cur->tag.blockNum + 1 != next->tag.blockNum)
				break;

			nblocks++;
			cur = next;
		}

		i += ahead;

		/* and finally tell the kernel to write the data to storage */
		reln = smgropen(currlocator, INVALID_PROC_NUMBER);
		smgrwriteback(reln, BufTagGetForkNum(&tag), tag.blockNum, nblocks);
	}

	/*
	 * Assume that writeback requests are only issued for buffers containing
	 * blocks of permanent relations.
	 */
	pgstat_count_io_op_time(IOOBJECT_RELATION, io_context,
							IOOP_WRITEBACK, io_start, wb_context->nr_pending, 0);

	wb_context->nr_pending = 0;
}
