// AUTO-DRAFT from postgres/postgres PR #aabd65a34aa5c6de7913df8cd4744e6af3387d71
  // <<< BUG ANCHOR
	/*
	 * Conflict log tables are managed by the system to record logical
	 * replication conflicts.
	 */
	if (IsConflictLogTableNamespace(RelationGetNamespace(rel)))
		ereport(ERROR,
				(errcode(ERRCODE_WRONG_OBJECT_TYPE),
				 errmsg("cannot lock rows in the conflict log table \"%s\"",
