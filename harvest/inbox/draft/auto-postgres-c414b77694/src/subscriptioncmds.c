// AUTO-DRAFT from postgres/postgres PR #39cc1abcd37efedbfc66bc46cbe975da9f4285cc
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <string.h>

static void
CheckAlterSubOption(Subscription *sub, const char *option,
					bool slot_needs_update, bool isTopLevel)
{
	Assert(strcmp(option, "failover") == 0 ||
		   strcmp(option, "two_phase") == 0 ||
		   strcmp(option, "retain_dead_tuples") == 0 ||
		   strcmp(option, "conflict_log_destination") == 0);

	/*
	 * Only the failover and two_phase options change the slot on the
	 * publisher. Altering retain_dead_tuples or conflict_log_destination does
	 * not.
	 */
	if (slot_needs_update)
		Assert(strcmp(option, "failover") == 0 ||
			   strcmp(option, "two_phase") == 0);

	/*
	 * Do not allow changing the option if the subscription is enabled. This
	 * is because both failover and two_phase options of the slot on the
	 * publisher cannot be modified if the slot is currently acquired by the
	 * existing walsender.
	 *
	 * Note that two_phase is enabled (aka changed from 'false' to 'true') on
	 * the publisher by the existing walsender, so we could have allowed that
	 * even when the subscription is enabled. But we kept this restriction for
	 * the sake of consistency and simplicity.
	 *
	 * Additionally, do not allow changing the retain_dead_tuples option when
	 * the subscription is enabled to prevent race conditions arising from the
	 * new option value being acknowledged asynchronously by the launcher and
	 * apply workers.
	 *
	 * Without the restriction, a race condition may arise when a user
	 * disables and immediately re-enables the retain_dead_tuples option. In
	 * this case, the launcher might drop the slot upon noticing the disabled
	 * action, while the apply worker may keep maintaining
	 * oldest_nonremovable_xid without noticing the option change. During this
	 * period, a transaction ID wraparound could falsely make this ID appear
	 * as if it originates from the future w.r.t the transaction ID stored in
	 * the slot maintained by launcher.
	 *
	 * Similarly, if the user enables retain_dead_tuples concurrently with the
	 * launcher starting the worker, the apply worker may start calculating
	 * oldest_nonremovable_xid before the launcher notices the enable action.
	 * Consequently, the launcher may update slot.xmin to a newer value than
	 * that maintained by the worker. In subsequent cycles, upon integrating
	 * the worker's oldest_nonremovable_xid, the launcher might detect a
	 * retreat in the calculated xmin, necessitating additional handling.
	 *
	 * XXX To address the above race conditions, we can define
	 * oldest_nonremovable_xid as FullTransactionId and adds the check to
	 * disallow retreating the conflict slot's xmin. For now, we kept the
	 * implementation simple by disallowing change to the retain_dead_tuples,
	 * but in the future we can change this after some more analysis.
	 *
	 * Note that we could restrict only the enabling of retain_dead_tuples to
	 * avoid the race conditions described above, but we maintain the
	 * restriction for both enable and disable operations for the sake of
	 * consistency.
	 *
	 * Also, when two_phase is enabled, do not allow changing the
	 * conflict_log_destination option to 'log' when the subscription is
	 * enabled; see AlterSubscription() and DropSubscription() for details.
	 */
	if (sub->enabled)
		ereport(ERROR,
				(errcode(ERRCODE_OBJECT_NOT_IN_PREREQUISITE_STATE),
				 errmsg("cannot set option \"%s\" for enabled subscription",
						option)));

	if (slot_needs_update)
	{
		StringInfoData cmd;

		/*
		 * A valid slot must be associated with the subscription for us to
		 * modify any of the slot's properties.
		 */
		if (!sub->slotname)
			ereport(ERROR,
					(errcode(ERRCODE_OBJECT_NOT_IN_PREREQUISITE_STATE),
					 errmsg("cannot set option \"%s\" for a subscription that does not have a slot name",
							option)));

		/* The changed option of the slot can't be rolled back. */
		initStringInfo(&cmd);
		appendStringInfo(&cmd, "ALTER SUBSCRIPTION ... SET (%s)", option);

		PreventInTransactionBlock(isTopLevel, cmd.data);
		pfree(cmd.data);
	}
}
/* …（同文件无关代码省略）… */
					CheckAlterSubOption(sub, "failover", update_failover,
										isTopLevel);

					values[Anum_pg_subscription_subfailover - 1] =
						BoolGetDatum(opts.failover);
					replaces[Anum_pg_subscription_subfailover - 1] = true;
