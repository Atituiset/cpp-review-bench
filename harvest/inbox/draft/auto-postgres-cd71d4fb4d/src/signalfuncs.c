// AUTO-DRAFT from postgres/postgres PR #e4c395d42479c21081f5c0d9fb063b4c97419f5c
#define SIGNAL_BACKEND_NOAUTOVAC 4
/* …（同文件无关代码省略）… */
	 * not advertising a role might have the importance of a superuser-owned
	 * backend, so treat it that way.  As an exception, we allow roles with
	 * privileges of pg_signal_autovacuum_worker to signal autovacuum workers
	 * (which do not advertise a role).
	 *
	 * Otherwise, users can signal backends for roles they have privileges of.
	 */
	if (!OidIsValid(proc->roleId) || superuser_arg(proc->roleId))
	{
		if (proc->backendType == B_AUTOVAC_WORKER)  // <<< BUG ANCHOR
		{
			if (!has_privs_of_role(GetUserId(), ROLE_PG_SIGNAL_AUTOVACUUM_WORKER))
				return SIGNAL_BACKEND_NOAUTOVAC;
