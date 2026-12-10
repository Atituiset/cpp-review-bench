// AUTO-DRAFT from postgres/postgres PR #05d296771878d1317e68d109c4157a05d66e7bd6

		/*
		 * Other processes, like the checkpointer and the bgwriter, can get
		 * here while the startup process is still doing crash recovery.
		 * Don't clear updateMinRecoveryPoint for them: if archive recovery
		 * was requested, the startup process sets minRecoveryPoint when crash
		 * recovery ends.
		 */
		LWLockAcquire(ControlFileLock, LW_SHARED);
