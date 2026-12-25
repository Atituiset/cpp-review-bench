// AUTO-DRAFT from postgres/postgres PR #7a473b426b4e1a733b4bedd0338dc5ee91bcbfcf
			ResolveRecoveryConflictWithDatabase(xlrec->db_id);
		}

		/* Drop any database-specific replication slots */
		ReplicationSlotsDropDBSlots(xlrec->db_id);
