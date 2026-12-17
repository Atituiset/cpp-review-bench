// AUTO-DRAFT from postgres/postgres PR #65ac47ad684fa498e4a73f260acf816e689f0253
			 xlrec.oldestOffset,
			 MXOffsetToMemberSegment(xlrec.oldestOffset));

		/* should not be required, but more than cheap enough */
		LWLockAcquire(MultiXactTruncationLock, LW_EXCLUSIVE);
