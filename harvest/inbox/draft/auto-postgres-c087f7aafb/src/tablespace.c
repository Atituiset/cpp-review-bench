// AUTO-DRAFT from postgres/postgres PR #9a96fa1fb5bb237355a81ae9580365c4193bb0fe
		/* Close all smgr fds in all backends. */
		WaitForProcSignalBarrier(EmitProcSignalBarrier(PROCSIGNAL_BARRIER_SMGRRELEASE));

		/*
		 * If we issued a WAL record for a drop tablespace it implies that
		 * there were no files in it at all when the DROP was done. That means
