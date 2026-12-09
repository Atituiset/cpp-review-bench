// AUTO-DRAFT from postgres/postgres PR #4e088f253bfb66b5ffd3b65742bb9e003fece614
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

static void
UpdateControlFile(void)
{
	update_controlfile(DataDir, ControlFile, true);
}
/* …（同文件无关代码省略）… */
	XLogCtl->lastSegSwitchTime = (pg_time_t) time(NULL);
	XLogCtl->lastSegSwitchLSN = EndOfLog;

	/* also initialize latestCompletedXid, to nextXid - 1 */
	LWLockAcquire(ProcArrayLock, LW_EXCLUSIVE);
	TransamVariables->latestCompletedXid = TransamVariables->nextXid;
	FullTransactionIdRetreat(&TransamVariables->latestCompletedXid);
	LWLockRelease(ProcArrayLock);

	/*
/* …（同文件无关代码省略）… */
	LWLockAcquire(ControlFileLock, LW_EXCLUSIVE);
	ControlFile->state = DB_IN_PRODUCTION;

	SpinLockAcquire(&XLogCtl->info_lck);
	ControlFile->data_checksum_version = XLogCtl->data_checksum_version;
	ControlFile->data_checksum_lsn = XLogCtl->data_checksum_lsn;
	ControlFile->data_checksum_is_local = XLogCtl->data_checksum_is_local;
	XLogCtl->SharedRecoveryState = RECOVERY_STATE_DONE;
	SpinLockRelease(&XLogCtl->info_lck);

	UpdateControlFile();
	LWLockRelease(ControlFileLock);
