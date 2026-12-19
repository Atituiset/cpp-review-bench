// AUTO-DRAFT from torvalds/linux PR #ae0542ad5667fc4714d3ccb02556e741411656e1
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
static struct xe_guc *
exec_queue_to_guc(struct xe_exec_queue *q)
{
	return &q->gt->uc.guc;
}
/* …（同文件无关代码省略）… */
#define EXEC_QUEUE_STATE_REGISTERED		(1 << 0)
#define EXEC_QUEUE_STATE_ENABLED		(1 << 1)
#define EXEC_QUEUE_STATE_PENDING_ENABLE		(1 << 2)
#define EXEC_QUEUE_STATE_PENDING_DISABLE	(1 << 3)
#define EXEC_QUEUE_STATE_DESTROYED		(1 << 4)
#define EXEC_QUEUE_STATE_SUSPENDED		(1 << 5)
/* …（同文件无关代码省略）… */
#define EXEC_QUEUE_STATE_KILLED			(1 << 7)
#define EXEC_QUEUE_STATE_WEDGED			(1 << 8)
#define EXEC_QUEUE_STATE_BANNED			(1 << 9)
#define EXEC_QUEUE_STATE_PENDING_RESUME		(1 << 10)
/* …（同文件无关代码省略）… */
static bool exec_queue_registered(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_REGISTERED;
}
/* …（同文件无关代码省略）… */
static bool exec_queue_enabled(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_ENABLED;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_enabled(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_ENABLED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static void clear_exec_queue_enabled(struct xe_exec_queue *q)
{
	atomic_and(~EXEC_QUEUE_STATE_ENABLED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_pending_enable(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_PENDING_ENABLE;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_pending_enable(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_PENDING_ENABLE, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_pending_disable(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_PENDING_DISABLE;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_pending_disable(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_PENDING_DISABLE, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_destroyed(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_DESTROYED;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_destroyed(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_DESTROYED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_banned(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_BANNED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_suspended(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_SUSPENDED;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_suspended(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_SUSPENDED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static void clear_exec_queue_suspended(struct xe_exec_queue *q)
{
	atomic_and(~EXEC_QUEUE_STATE_SUSPENDED, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_killed(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_KILLED;
}
/* …（同文件无关代码省略）… */
static bool exec_queue_wedged(struct xe_exec_queue *q)
{
	return atomic_read(&q->guc->state) & EXEC_QUEUE_STATE_WEDGED;
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_pending_resume(struct xe_exec_queue *q)
{
	atomic_or(EXEC_QUEUE_STATE_PENDING_RESUME, &q->guc->state);
}
/* …（同文件无关代码省略）… */
static bool exec_queue_killed_or_banned_or_wedged(struct xe_exec_queue *q)
{
	return (atomic_read(&q->guc->state) &
		(EXEC_QUEUE_STATE_WEDGED | EXEC_QUEUE_STATE_KILLED |
		 EXEC_QUEUE_STATE_BANNED));
}
/* …（同文件无关代码省略）… */
static void __release_guc_id(struct xe_guc *guc, struct xe_exec_queue *q,
			     int count)
{
	int i;

	mutex_lock(&guc->submission_state.lock);

	for (i = 0; i < count; ++i)
		xa_erase(&guc->submission_state.exec_queue_lookup,
			 q->guc->id + i);

	xe_guc_id_mgr_release_locked(&guc->submission_state.idm,
				     q->guc->id, q->width);

	mutex_unlock(&guc->submission_state.lock);
}
/* …（同文件无关代码省略）… */
static int alloc_guc_id(struct xe_guc *guc, struct xe_exec_queue *q)
{
	int ret, i;

	mutex_lock(&guc->submission_state.lock);
	ret = xe_guc_id_mgr_reserve_locked(&guc->submission_state.idm,
					   q->width);
	mutex_unlock(&guc->submission_state.lock);
	if (ret < 0)
		return ret;

	q->guc->id = ret;

	/* Reserve empty slots. */
	for (i = 0; i < q->width; ++i) {
		ret = xa_insert(&guc->submission_state.exec_queue_lookup,
				 q->guc->id + i, NULL, GFP_KERNEL);
		if (ret)
			goto err_release;
	}

	return 0;

err_release:
	__release_guc_id(guc, q, i);

	return ret;
}
/* …（同文件无关代码省略）… */
struct exec_queue_policy {
	u32 count;
	struct guc_update_exec_queue_policy h2g;
};
/* …（同文件无关代码省略）… */
static u32 __guc_exec_queue_policy_action_size(struct exec_queue_policy *policy)
{
	size_t bytes = sizeof(policy->h2g.header) +
		       (sizeof(policy->h2g.klv[0]) * policy->count);

	return bytes / sizeof(u32);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_policy_start_klv(struct exec_queue_policy *policy,
					      u16 guc_id)
{
	policy->h2g.header.action =
		XE_GUC_ACTION_HOST2GUC_UPDATE_CONTEXT_POLICIES;
	policy->h2g.header.guc_id = guc_id;
	policy->count = 0;
}
/* …（同文件无关代码省略）… */
static void init_policies(struct xe_guc *guc, struct xe_exec_queue *q)
{
	struct exec_queue_policy policy;
	enum xe_exec_queue_priority prio = q->sched_props.priority;
	u32 timeslice_us = q->sched_props.timeslice_us;
	u32 slpc_exec_queue_freq_req = 0;
	u32 preempt_timeout_us = q->sched_props.preempt_timeout_us;

	xe_gt_assert(guc_to_gt(guc), exec_queue_registered(q) &&
		     !xe_exec_queue_is_multi_queue_secondary(q));

	if (q->flags & EXEC_QUEUE_FLAG_LOW_LATENCY)
		slpc_exec_queue_freq_req |= SLPC_CTX_FREQ_REQ_IS_COMPUTE;

	__guc_exec_queue_policy_start_klv(&policy, q->guc->id);
	__guc_exec_queue_policy_add_priority(&policy, xe_exec_queue_prio_to_guc[prio]);
	__guc_exec_queue_policy_add_execution_quantum(&policy, timeslice_us);
	__guc_exec_queue_policy_add_preemption_timeout(&policy, preempt_timeout_us);
	__guc_exec_queue_policy_add_slpc_exec_queue_freq_req(&policy,
							     slpc_exec_queue_freq_req);

	xe_guc_ct_send(&guc->ct, (u32 *)&policy.h2g,
		       __guc_exec_queue_policy_action_size(&policy), 0, 0);
}
/* …（同文件无关代码省略）… */
static void set_min_preemption_timeout(struct xe_guc *guc, struct xe_exec_queue *q)
{
	struct exec_queue_policy policy;

	xe_assert(guc_to_xe(guc), !xe_exec_queue_is_multi_queue_secondary(q));

	__guc_exec_queue_policy_start_klv(&policy, q->guc->id);
	__guc_exec_queue_policy_add_preemption_timeout(&policy, 1);

	xe_guc_ct_send(&guc->ct, (u32 *)&policy.h2g,
		       __guc_exec_queue_policy_action_size(&policy), 0, 0);
}
/* …（同文件无关代码省略）… */
static bool vf_recovery(struct xe_guc *guc)
{
	return xe_gt_recovery_pending(guc_to_gt(guc));
}
/* …（同文件无关代码省略）… */
static void xe_guc_exec_queue_group_trigger_cleanup(struct xe_exec_queue *q)
{
	struct xe_exec_queue *primary = xe_exec_queue_multi_queue_primary(q);
	struct xe_exec_queue_group *group = q->multi_queue.group;
	struct xe_exec_queue *eq;

	xe_gt_assert(guc_to_gt(exec_queue_to_guc(q)),
		     xe_exec_queue_is_multi_queue(q));

	/* Group banned, skip timeout check in TDR */
	WRITE_ONCE(group->banned, true);
	xe_guc_exec_queue_trigger_cleanup(primary);

	mutex_lock(&group->list_lock);
	list_for_each_entry(eq, &group->list, multi_queue.link)
		xe_guc_exec_queue_trigger_cleanup(eq);
	mutex_unlock(&group->list_lock);
}
/* …（同文件无关代码省略）… */
static void set_exec_queue_group_banned(struct xe_exec_queue *q)
{
	struct xe_exec_queue *primary = xe_exec_queue_multi_queue_primary(q);
	struct xe_exec_queue_group *group = q->multi_queue.group;
	struct xe_exec_queue *eq;

	/* Ban all queues of the multi-queue group */
	xe_gt_assert(guc_to_gt(exec_queue_to_guc(q)),
		     xe_exec_queue_is_multi_queue(q));
	set_exec_queue_banned(primary);

	mutex_lock(&group->list_lock);
	list_for_each_entry(eq, &group->list, multi_queue.link)
		set_exec_queue_banned(eq);
	mutex_unlock(&group->list_lock);
}
/* …（同文件无关代码省略）… */
static void xe_guc_exec_queue_group_cgp_update(struct xe_device *xe,
					       struct xe_exec_queue *q)
{
	struct xe_exec_queue_group *group = q->multi_queue.group;
	u32 guc_id = group->primary->guc->id;

	/* Currently implementing CGP version 1.0 */
	xe_map_wr(xe, &group->cgp_bo->vmap, 0, u32,
		  1 << CGP_VERSION_MAJOR_SHIFT);

	xe_map_wr(xe, &group->cgp_bo->vmap,
		  (32 + q->multi_queue.pos * 2) * sizeof(u32),
		  u32, lower_32_bits(xe_lrc_descriptor(q->lrc[0])));

	xe_map_wr(xe, &group->cgp_bo->vmap,
		  (33 + q->multi_queue.pos * 2) * sizeof(u32),
		  u32, guc_id);

	if (q->multi_queue.pos / 32) {
		xe_map_wr(xe, &group->cgp_bo->vmap, 17 * sizeof(u32),
			  u32, BIT(q->multi_queue.pos % 32));
		xe_map_wr(xe, &group->cgp_bo->vmap, 16 * sizeof(u32), u32, 0);
	} else {
		xe_map_wr(xe, &group->cgp_bo->vmap, 16 * sizeof(u32),
			  u32, BIT(q->multi_queue.pos));
		xe_map_wr(xe, &group->cgp_bo->vmap, 17 * sizeof(u32), u32, 0);
	}
}
/* …（同文件无关代码省略）… */
#define CGP_SYNC_REGISTRATION			BIT(0)
/* …（同文件无关代码省略）… */
static void xe_guc_exec_queue_group_cgp_sync(struct xe_guc *guc,
					     struct xe_exec_queue *q,
					     const u32 *action, u32 len,
					     unsigned int flags)
{
	struct xe_exec_queue_group *group = q->multi_queue.group;
	struct xe_device *xe = guc_to_xe(guc);
	enum xe_multi_queue_priority priority;
	long ret;

	/*
	 * As all queues of a multi queue group use single drm scheduler
	 * submit workqueue, CGP synchronization with GuC are serialized.
	 * Hence, no locking is required here.
	 * Wait for any pending CGP_SYNC_DONE response before updating the
	 * CGP page and sending CGP_SYNC message.
	 */
	ret = wait_event_timeout(guc->ct.wq,
				 !READ_ONCE(group->sync_pending) ||
				 xe_guc_read_stopped(guc) || vf_recovery(guc),
				 HZ);
	if ((!ret && !vf_recovery(guc)) || xe_guc_read_stopped(guc)) {
		/* CGP_SYNC failed. Reset gt, cleanup the group */
		xe_gt_warn(guc_to_gt(guc), "Wait for CGP_SYNC_DONE response failed!\n");
		set_exec_queue_group_banned(q);
		xe_gt_reset_async(q->gt);
		xe_guc_exec_queue_group_trigger_cleanup(q);
		return;
	}

	/*
	 * If woken by VF migration recovery, do not touch the CGP or send: the
	 * message would be lost and, for a registration, GuC must (re-)register
	 * the context before its CGP entry may be read. Flag the queue so revert
	 * replays it - a registration by re-registration, a dynamic update by a
	 * replayed CGP_SYNC - and bail.
	 */
	if (vf_recovery(guc)) {
		if (flags & CGP_SYNC_REGISTRATION)
			q->guc->multi_queue.re_register = true;
		else
			q->guc->multi_queue.re_update = true;
		return;
	}

	scoped_guard(spinlock, &q->multi_queue.lock)
		priority = q->multi_queue.priority;

	xe_lrc_set_multi_queue_priority(q->lrc[0], priority);
	xe_guc_exec_queue_group_cgp_update(xe, q);

	/*
	 * Record the nature of this outstanding sync so revert can replay it if
	 * its CGP_SYNC_DONE is lost across a migration: a registration is
	 * recovered by re-registration, a dynamic update by a replayed CGP_SYNC.
	 */
	if (flags & CGP_SYNC_REGISTRATION) {
		q->guc->multi_queue.registering_cgp = true;
		q->guc->multi_queue.updating_cgp = false;
	} else {
		q->guc->multi_queue.updating_cgp = true;
		q->guc->multi_queue.registering_cgp = false;
	}
	WRITE_ONCE(group->cgp_update_q, q);
	WRITE_ONCE(group->sync_pending, true);
	xe_guc_ct_send(&guc->ct, action, len, G2H_LEN_DW_MULTI_QUEUE_CONTEXT, 1);
}
/* …（同文件无关代码省略）… */
static void guc_exec_queue_send_cgp_sync(struct xe_exec_queue *q, unsigned int flags)
{
#define MAX_MULTI_QUEUE_CGP_SYNC_SIZE	(2)
	struct xe_guc *guc = exec_queue_to_guc(q);
	struct xe_exec_queue_group *group = q->multi_queue.group;
	u32 action[MAX_MULTI_QUEUE_CGP_SYNC_SIZE];
	int len = 0;

	action[len++] = XE_GUC_ACTION_MULTI_QUEUE_CONTEXT_CGP_SYNC;
	action[len++] = group->primary->guc->id;

	xe_gt_assert(guc_to_gt(guc), len <= MAX_MULTI_QUEUE_CGP_SYNC_SIZE);
#undef MAX_MULTI_QUEUE_CGP_SYNC_SIZE

	xe_guc_exec_queue_group_cgp_sync(guc, q, action, len, flags);
}
/* …（同文件无关代码省略）… */
#define RESUME_PENDING	~0x0ull
/* …（同文件无关代码省略）… */
int xe_guc_read_stopped(struct xe_guc *guc)
{
	return atomic_read(&guc->submission_state.stopped);
}
/* …（同文件无关代码省略）… */
#define MAKE_SCHED_CONTEXT_ACTION(q, enable_disable)			\
	u32 action[] = {						\
		XE_GUC_ACTION_SCHED_CONTEXT_MODE_SET,			\
		q->guc->id,						\
		GUC_CONTEXT_##enable_disable,				\
	}
/* …（同文件无关代码省略）… */
static void disable_scheduling_deregister(struct xe_guc *guc,
					  struct xe_exec_queue *q)
{
	MAKE_SCHED_CONTEXT_ACTION(q, DISABLE);
	int ret;

	if (!xe_exec_queue_is_multi_queue_secondary(q))
		set_min_preemption_timeout(guc, q);

	smp_rmb();
	ret = wait_event_timeout(guc->ct.wq,
				 (!exec_queue_pending_enable(q) &&
				  !exec_queue_pending_disable(q)) ||
					 xe_guc_read_stopped(guc) ||
					 vf_recovery(guc),
				 HZ * 5);
	if (!ret && !vf_recovery(guc)) {
		struct xe_gpu_scheduler *sched = &q->guc->sched;

		xe_gt_warn(q->gt, "Pending enable/disable failed to respond\n");
		xe_sched_submission_start(sched);
		xe_gt_reset_async(q->gt);
		xe_sched_tdr_queue_imm(sched);
		return;
	}

	clear_exec_queue_enabled(q);
	set_exec_queue_pending_disable(q);
	set_exec_queue_destroyed(q);
	trace_xe_exec_queue_scheduling_disable(q);

	/*
	 * Reserve space for both G2H here as the 2nd G2H is sent from a G2H
	 * handler and we are not allowed to reserved G2H space in handlers.
	 */
	if (xe_exec_queue_is_multi_queue_secondary(q))
		handle_multi_queue_secondary_sched_done(guc, q, 0);
	else
		xe_guc_ct_send(&guc->ct, action, ARRAY_SIZE(action),
			       G2H_LEN_DW_SCHED_CONTEXT_MODE_SET +
			       G2H_LEN_DW_DEREGISTER_CONTEXT, 2);
}
/* …（同文件无关代码省略）… */
static void enable_scheduling(struct xe_exec_queue *q)
{
	MAKE_SCHED_CONTEXT_ACTION(q, ENABLE);
	struct xe_guc *guc = exec_queue_to_guc(q);
	int ret;

	xe_gt_assert(guc_to_gt(guc), !exec_queue_destroyed(q));
	xe_gt_assert(guc_to_gt(guc), exec_queue_registered(q));
	xe_gt_assert(guc_to_gt(guc), !exec_queue_pending_disable(q));
	xe_gt_assert(guc_to_gt(guc), !exec_queue_pending_enable(q));

	set_exec_queue_pending_enable(q);
	set_exec_queue_enabled(q);
	trace_xe_exec_queue_scheduling_enable(q);

	if (xe_exec_queue_is_multi_queue_secondary(q))
		handle_multi_queue_secondary_sched_done(guc, q, 1);
	else
		xe_guc_ct_send(&guc->ct, action, ARRAY_SIZE(action),
			       G2H_LEN_DW_SCHED_CONTEXT_MODE_SET, 1);

	ret = wait_event_timeout(guc->ct.wq,
				 !exec_queue_pending_enable(q) ||
				 xe_guc_read_stopped(guc) ||
				 vf_recovery(guc), HZ * 5);
	if ((!ret && !vf_recovery(guc)) || xe_guc_read_stopped(guc)) {
		xe_gt_warn(guc_to_gt(guc), "Schedule enable failed to respond");
		set_exec_queue_banned(q);
		xe_gt_reset_async(q->gt);
		xe_sched_tdr_queue_imm(&q->guc->sched);
	}
}
/* …（同文件无关代码省略）… */
static void disable_scheduling(struct xe_exec_queue *q, bool immediate)
{
	MAKE_SCHED_CONTEXT_ACTION(q, DISABLE);
	struct xe_guc *guc = exec_queue_to_guc(q);

	xe_gt_assert(guc_to_gt(guc), !exec_queue_destroyed(q));
	xe_gt_assert(guc_to_gt(guc), exec_queue_registered(q));
	xe_gt_assert(guc_to_gt(guc), !exec_queue_pending_disable(q));

	if (immediate && !xe_exec_queue_is_multi_queue_secondary(q))
		set_min_preemption_timeout(guc, q);
	clear_exec_queue_enabled(q);
	set_exec_queue_pending_disable(q);
	trace_xe_exec_queue_scheduling_disable(q);

	if (xe_exec_queue_is_multi_queue_secondary(q))
		handle_multi_queue_secondary_sched_done(guc, q, 0);
	else
		xe_guc_ct_send(&guc->ct, action, ARRAY_SIZE(action),
			       G2H_LEN_DW_SCHED_CONTEXT_MODE_SET, 1);
}
/* …（同文件无关代码省略）… */
static void guc_exec_queue_do_destroy(struct xe_exec_queue *q)
{
	struct xe_guc_exec_queue *ge = q->guc;
	struct xe_guc *guc = exec_queue_to_guc(q);
	struct xe_device *xe = guc_to_xe(guc);
	struct drm_device *drm = &xe->drm;

	/*
	 * guc_exec_queue_fini() drops the queue's drm_device ref.
	 * Keep the device alive until the PM-runtime guard unwinds.
	 */
	drm_dev_get(drm);

	scoped_guard(xe_pm_runtime, xe) {
		trace_xe_exec_queue_destroy(q);

		/* Confirm no work left behind accessing device structures */
		cancel_delayed_work_sync(&ge->sched.base.work_tdr);

		xe_exec_queue_fini(q);
	}

	drm_dev_put(drm);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_destroy_async(struct work_struct *w)
{
	struct xe_guc_exec_queue *ge =
		container_of(w, struct xe_guc_exec_queue, destroy_async);

	guc_exec_queue_do_destroy(ge->q);
}
/* …（同文件无关代码省略）… */
static void guc_exec_queue_destroy_async(struct xe_exec_queue *q)
{
	INIT_WORK(&q->guc->destroy_async, __guc_exec_queue_destroy_async);
	xe_destroy_wq_queue(&q->guc->destroy_async);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_cleanup(struct xe_sched_msg *msg,
						 bool bound)
{
	struct xe_exec_queue *q = msg->private_data;
	struct xe_guc *guc = exec_queue_to_guc(q);

	trace_xe_exec_queue_cleanup_entity(q);

	/*
	 * Expected state transitions for cleanup:
	 * - If the exec queue is registered and GuC firmware is running, we must first
	 *   disable scheduling and deregister the queue to ensure proper teardown and
	 *   resource release in the GuC, then destroy the exec queue on driver side.
	 * - If the GuC is already stopped (e.g., during driver unload or GPU reset),
	 *   we cannot expect a response for the deregister request. In this case,
	 *   it is safe to directly destroy the exec queue on driver side, as the GuC
	 *   will not process further requests and all resources must be cleaned up locally.
	 */
	/* A wedged GuC won't answer the H2G, so tear down on the driver side. */
	if (bound && !exec_queue_wedged(q) && exec_queue_registered(q) &&
	    xe_uc_fw_is_running(&guc->fw))
		disable_scheduling_deregister(guc, q);
	else
		guc_exec_queue_destroy_async(q);
}
/* …（同文件无关代码省略）… */
static bool guc_exec_queue_allowed_to_change_state(struct xe_exec_queue *q)
{
	return !exec_queue_killed_or_banned_or_wedged(q) && exec_queue_registered(q);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_set_sched_props(struct xe_sched_msg *msg,
							 bool bound)
{
	struct xe_exec_queue *q = msg->private_data;
	struct xe_guc *guc = exec_queue_to_guc(q);

	if (guc_exec_queue_allowed_to_change_state(q) && bound)
		init_policies(guc, q);
	kfree(msg);
}
/* …（同文件无关代码省略）… */
static void suspend_wait_wake(struct xe_exec_queue *q)
{
	struct xe_guc *guc = exec_queue_to_guc(q);
	struct xe_device *xe = guc_to_xe(guc);

	/*
	 * We use a GuC shared wait queue for VFs because the VF resfix start
	 * interrupt must be able to wake all instances of suspend_wait. This
	 * prevents the VF migration worker from being starved during
	 * scheduling.
	 */
	if (IS_SRIOV_VF(xe))
		wake_up_all(&guc->ct.wq);
	else
		wake_up(&q->guc->suspend_wait);
}
/* …（同文件无关代码省略）… */
static void __suspend_fence_signal(struct xe_exec_queue *q)
{
	if (!q->guc->suspend_pending)
		return;

	WRITE_ONCE(q->guc->suspend_pending, false);
	suspend_wait_wake(q);
}
/* …（同文件无关代码省略）… */
static void suspend_fence_signal(struct xe_exec_queue *q)
{
	struct xe_guc *guc = exec_queue_to_guc(q);

	xe_gt_assert(guc_to_gt(guc), exec_queue_suspended(q) || exec_queue_killed(q) ||
		     xe_guc_read_stopped(guc));
	xe_gt_assert(guc_to_gt(guc), q->guc->suspend_pending);

	__suspend_fence_signal(q);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_suspend(struct xe_sched_msg *msg,
						 bool bound)
{
	struct xe_exec_queue *q = msg->private_data;
	struct xe_guc *guc = exec_queue_to_guc(q);

	if (guc_exec_queue_allowed_to_change_state(q) && !exec_queue_suspended(q) &&
	    exec_queue_enabled(q) && bound) {
		wait_event(guc->ct.wq, vf_recovery(guc) ||
			   ((q->guc->resume_time != RESUME_PENDING ||
			   xe_guc_read_stopped(guc)) && !exec_queue_pending_disable(q)));

		if (!xe_guc_read_stopped(guc)) {
			s64 since_resume_ms =
				ktime_ms_delta(ktime_get(),
					       q->guc->resume_time);
			s64 wait_ms = q->vm->preempt.min_run_period_ms -
				since_resume_ms;

			if (wait_ms > 0 && q->guc->resume_time)
				xe_sleep_relaxed_ms(wait_ms);

			set_exec_queue_suspended(q);
			disable_scheduling(q, false);
		}
	} else if (q->guc->suspend_pending) {
		set_exec_queue_suspended(q);
		suspend_fence_signal(q);
	}
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_resume(struct xe_sched_msg *msg,
						bool bound)
{
	struct xe_exec_queue *q = msg->private_data;

	if (guc_exec_queue_allowed_to_change_state(q) && bound) {
		clear_exec_queue_suspended(q);
		if (!exec_queue_enabled(q)) {
			q->guc->resume_time = RESUME_PENDING;
			set_exec_queue_pending_resume(q);
			enable_scheduling(q);
		}
	} else {
		clear_exec_queue_suspended(q);
	}
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_set_multi_queue_priority(struct xe_sched_msg *msg,
								  bool bound)
{
	struct xe_exec_queue *q = msg->private_data;

	if (guc_exec_queue_allowed_to_change_state(q) && bound)
		guc_exec_queue_send_cgp_sync(q, 0);

	kfree(msg);
}
/* …（同文件无关代码省略）… */
static void __guc_exec_queue_process_msg_cgp_sync(struct xe_sched_msg *msg,
						  bool bound)
{
	struct xe_exec_queue *q = msg->private_data;

	/*
	 * Replay a dynamic CGP update lost across VF migration by re-issuing the
	 * CGP update + CGP_SYNC (re-applies the current priority from
	 * q->multi_queue.priority).
	 */
	if (guc_exec_queue_allowed_to_change_state(q) && bound)
		guc_exec_queue_send_cgp_sync(q, 0);
}
/* …（同文件无关代码省略）… */
#define CLEANUP				1	/* Non-zero values to catch uninitialized msg */
#define SET_SCHED_PROPS			2
#define SUSPEND				3
#define RESUME				4
#define SET_MULTI_QUEUE_PRIORITY	5
#define CGP_SYNC_MSG			6
#define OPCODE_MASK	0xf
/* …（同文件无关代码省略）… */
#define MSG_PM_REF	BIT(10)
/* …（同文件无关代码省略）… */
static void guc_exec_queue_process_msg(struct xe_sched_msg *msg)
{
	struct xe_device *xe = guc_to_xe(exec_queue_to_guc(msg->private_data));
	int idx;
	bool pm_ref = !!(msg->opcode & MSG_PM_REF);
	bool bound = drm_dev_enter(&xe->drm, &idx);

	trace_xe_sched_msg_recv(msg);

	switch (msg->opcode & OPCODE_MASK) {
	case CLEANUP:
		__guc_exec_queue_process_msg_cleanup(msg, bound);
		break;
	case SET_SCHED_PROPS:
		__guc_exec_queue_process_msg_set_sched_props(msg, bound);
		break;
	case SUSPEND:
		__guc_exec_queue_process_msg_suspend(msg, bound);
		break;
	case RESUME:
		__guc_exec_queue_process_msg_resume(msg, bound);
		break;
	case SET_MULTI_QUEUE_PRIORITY:
		__guc_exec_queue_process_msg_set_multi_queue_priority(msg, bound);
		break;
	case CGP_SYNC_MSG:
		__guc_exec_queue_process_msg_cgp_sync(msg, bound);
		break;
	default:
		XE_WARN_ON("Unknown message type");
	}

	if (pm_ref)
		xe_pm_runtime_put(xe);

	if (bound)
		drm_dev_exit(idx);
}
/* …（同文件无关代码省略）… */
	.process_msg = guc_exec_queue_process_msg,
};

static int guc_exec_queue_init(struct xe_exec_queue *q)
{
	struct xe_gpu_scheduler *sched;
/* …（同文件无关代码省略）… */
	for (i = 0; i < MAX_STATIC_MSG_TYPE; ++i)
		INIT_LIST_HEAD(&ge->static_msgs[i].link);

	timeout = (q->vm && xe_vm_in_lr_mode(q->vm)) ? MAX_SCHEDULE_TIMEOUT :
		  msecs_to_jiffies(q->sched_props.job_timeout_ms);

	err = alloc_guc_id(guc, q);
	if (err)
/* …（同文件无关代码省略）… */
						     xe_lrc_ring_head(q->lrc[i]));
			}
		}
		xe_sched_resubmit_jobs(sched);
	}

/* …（同文件无关代码省略）… */
static void handle_sched_done(struct xe_guc *guc, struct xe_exec_queue *q,
			      u32 runnable_state)
{
	trace_xe_exec_queue_scheduling_done(q);

	if (runnable_state == 1) {
		xe_gt_assert(guc_to_gt(guc), exec_queue_pending_enable(q));

		q->guc->resume_time = ktime_get();
		clear_exec_queue_pending_resume(q);
		clear_exec_queue_pending_enable(q);
		smp_wmb();
		wake_up_all(&guc->ct.wq);
	} else {
		bool was_pending;

		xe_gt_assert(guc_to_gt(guc), runnable_state == 0);
		xe_gt_assert(guc_to_gt(guc), exec_queue_pending_disable(q));

		/*
		 * A TDR stops the scheduler, which can trap a queued SUSPEND
		 * message, and then issues a disable of its own. suspend_pending
		 * is still set in that case, so only attribute this SCHED_DONE
		 * to a suspend if the SUSPEND message actually ran, i.e. it
		 * marked the queue suspended before disabling scheduling. The
		 * trapped message completes the suspend once submission
		 * restarts.
		 */
		xe_sched_msg_lock(&q->guc->sched);
		was_pending = q->guc->suspend_pending && exec_queue_suspended(q);
		if (was_pending) {
			clear_exec_queue_pending_disable(q);
			suspend_fence_signal(q);
		}
		xe_sched_msg_unlock(&q->guc->sched);

		if (!was_pending) {
			/*
			 * Make sure to clear the pending_disable only after
			 * sampling the destroyed state. We want to ensure we
			 * don't trigger the unregister too early with something
			 * intending to only disable scheduling. The caller
			 * doing the destroy must wait for an ongoing
			 * pending_disable before marking as destroyed.
			 */
			bool destroyed = exec_queue_destroyed(q);

			clear_exec_queue_pending_disable(q);
			if (destroyed)
				deregister_exec_queue(guc, q);
		}

		/*
		 * Wake after pending_disable is cleared, not before, so waiters
		 * such as the TDR see the updated state on the first re-check.
		 */
		smp_wmb();
		wake_up_all(&guc->ct.wq);
	}
}
/* …（同文件无关代码省略）… */
static void handle_multi_queue_secondary_sched_done(struct xe_guc *guc,
						    struct xe_exec_queue *q,
						    u32 runnable_state)
{
	/* Take CT lock here as handle_sched_done() do send a h2g message */
	mutex_lock(&guc->ct.lock);
	handle_sched_done(guc, q, runnable_state);
	mutex_unlock(&guc->ct.lock);
}
