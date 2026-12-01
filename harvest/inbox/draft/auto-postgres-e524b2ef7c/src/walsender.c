// AUTO-DRAFT from postgres/postgres PR #93f5e9d405f84079f429c61d1e0f2d7dc5476765
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
			last_flush = now;
		}

		WalSndWait(wakeEvents, sleeptime, wait_event, loc);
	}

	/* reactivate latch so WalSndLoop knows to continue */
/* …（同文件无关代码省略）… */
XLogRecPtr
GetStandbyFlushRecPtr(TimeLineID *tli)
{
	XLogRecPtr	replayPtr;
	TimeLineID	replayTLI;
	XLogRecPtr	receivePtr;
	TimeLineID	receiveTLI;
	XLogRecPtr	result;

	Assert(am_cascading_walsender || IsSyncingReplicationSlots());

	/*
	 * We can safely send what's already been replayed. Also, if walreceiver
	 * is streaming WAL from the same timeline, we can send anything that it
	 * has streamed, but hasn't been replayed yet.
	 */

	receivePtr = GetWalRcvFlushRecPtr(NULL, &receiveTLI);
	replayPtr = GetXLogReplayRecPtr(&replayTLI);

	if (tli)
		*tli = replayTLI;

	result = replayPtr;
	if (receiveTLI == replayTLI && receivePtr > replayPtr)
		result = receivePtr;

	return result;
}
/* …（同文件无关代码省略）… */
 * on postmaster death.
 *
 * target_lsn is the required WAL position for
 * WAIT_EVENT_WAL_SENDER_WAIT_FOR_WAL and is unused for other wait events.
 */
static void
WalSndWait(uint32 socket_events, long timeout, uint32 wait_event,
		   XLogRecPtr target_lsn)
{
	WaitEvent	event;

	ModifyWaitEvent(FeBeWaitSet, FeBeWaitSetSocketPos, socket_events, NULL);

	/*
	 * We use a condition variable to efficiently wake up walsenders in
	 * WalSndWakeup().
	 *
	 * Every walsender prepares to sleep on a shared memory CV. Note that it
	 * just prepares to sleep on the CV (i.e., adds itself to the CV's
	 * waitlist), but does not actually wait on the CV (IOW, it never calls
	 * ConditionVariableSleep()). It still uses WaitEventSetWait() for
	 * waiting, because we also need to wait for socket events. The processes
	 * (startup process, walreceiver etc.) wanting to wake up walsenders use
	 * ConditionVariableBroadcast(), which in turn calls SetLatch(), helping
	 * walsenders come out of WaitEventSetWait().
	 *
	 * This approach is simple and efficient because, one doesn't have to loop
	 * through all the walsenders slots, with a spinlock acquisition and
	 * release for every iteration, just to wake up only the waiting
	 * walsenders. It makes WalSndWakeup() callers' life easy.
	 *
	 * XXX: A desirable future improvement would be to add support for CVs
	 * into WaitEventSetWait().
	 *
	 * And, we use separate shared memory CVs for physical and logical
	 * walsenders for selective wake ups, see WalSndWakeup() for more details.
	 *
	 * If the wait event is WAIT_FOR_STANDBY_CONFIRMATION, wait on another CV
	 * until awakened by physical walsenders after the walreceiver confirms
	 * the receipt of the LSN.
	 */
	if (wait_event == WAIT_EVENT_WAIT_FOR_STANDBY_CONFIRMATION)
		ConditionVariablePrepareToSleep(&WalSndCtl->wal_confirm_rcv_cv);
	else if (MyWalSnd->kind == REPLICATION_KIND_PHYSICAL)
	{
		ConditionVariablePrepareToSleep(&WalSndCtl->wal_flush_cv);

		/*
		 * Recheck the conditions tested by XLogSendPhysical() now that we're
		 * on the waitlist. Otherwise, we could miss a wakeup for a WAL flush,
		 * promotion, or timeline switch that occurred before we joined it.
		 */
		if (wait_event == WAIT_EVENT_WAL_SENDER_MAIN &&
			!sendTimeLineIsHistoric && !pq_is_send_pending())
		{
			XLogRecPtr	flushPtr;
			bool		becameHistoric = false;

			Assert(WalSndCaughtUp);
			Assert(!streamingDoneSending);

			if (am_cascading_walsender)
			{
				TimeLineID	flushTLI;

				flushPtr = GetStandbyFlushRecPtr(&flushTLI);

				/*
				 * Promotion or a timeline switch need not advance the flush
				 * pointer.  Let XLogSendPhysical() handle the now-historic
				 * timeline.
				 */
				becameHistoric = !RecoveryInProgress() ||
					sendTimeLine != flushTLI;
			}
			else
				flushPtr = GetFlushRecPtr(NULL);

			if (flushPtr > sentPtr || becameHistoric)
			{
				ConditionVariableCancelSleep();
				return;
			}
		}
	}
	else if (MyWalSnd->kind == REPLICATION_KIND_LOGICAL)
	{
		ConditionVariablePrepareToSleep(&WalSndCtl->wal_replay_cv);

		/*
		 * Recheck the WAL position tested by WalSndWaitForWal() now that
		 * we're on the waitlist. Otherwise, we could miss a wakeup for a WAL
		 * flush or replay that occurred before we joined it.
		 */
		if (wait_event == WAIT_EVENT_WAL_SENDER_WAIT_FOR_WAL)
		{
			XLogRecPtr	flushPtr;

			Assert(XLogRecPtrIsValid(target_lsn));

			if (!RecoveryInProgress())
				flushPtr = GetFlushRecPtr(NULL);
			else
				flushPtr = GetXLogReplayRecPtr(NULL);

			if (flushPtr >= target_lsn)
			{
				ConditionVariableCancelSleep();
				return;
			}
		}
	}

	if (WaitEventSetWait(FeBeWaitSet, timeout, &event, 1, wait_event) == 1 &&
		(event.events & WL_POSTMASTER_DEATH))
	{
		ConditionVariableCancelSleep();
		proc_exit(1);
	}

	ConditionVariableCancelSleep();
}
