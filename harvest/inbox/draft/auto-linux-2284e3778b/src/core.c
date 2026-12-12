// AUTO-DRAFT from torvalds/linux PR #b2b9d9a90507470ef5de629a96f9ec625c7c606a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
struct remote_function_call {
	struct task_struct	*p;
	remote_function_f	func;
	void			*info;
	int			ret;
};
/* …（同文件无关代码省略）… */
static void remote_function(void *data)
{
	struct remote_function_call *tfc = data;
	struct task_struct *p = tfc->p;

	if (p) {
		/* -EAGAIN */
		if (task_cpu(p) != smp_processor_id())
			return;

		/*
		 * Now that we're on right CPU with IRQs disabled, we can test
		 * if we hit the right task without races.
		 */

		tfc->ret = -ESRCH; /* No such (running) process */
		if (p != current)
			return;
	}

	tfc->ret = tfc->func(tfc->info);
}
/* …（同文件无关代码省略）… */
static int
task_function_call(struct task_struct *p, remote_function_f func, void *info)
{
	struct remote_function_call data = {
		.p	= p,
		.func	= func,
		.info	= info,
		.ret	= -EAGAIN,
	};
	int ret;

	for (;;) {
		ret = smp_call_function_single(task_cpu(p), remote_function,
					       &data, 1);
		if (!ret)
			ret = data.ret;

		if (ret != -EAGAIN)
			break;

		cond_resched();
	}

	return ret;
}
/* …（同文件无关代码省略）… */
enum event_type_t {
	EVENT_FLEXIBLE	= 0x01,
	EVENT_PINNED	= 0x02,
	EVENT_TIME	= 0x04,
	EVENT_FROZEN	= 0x08,
	/* see ctx_resched() for details */
	EVENT_CPU	= 0x10,
	EVENT_CGROUP	= 0x20,

	/*
	 * EVENT_GUEST is set when scheduling in/out events between the host
	 * and a guest with a mediated vPMU.  Among other things, EVENT_GUEST
	 * is used:
	 *
	 * - In for_each_epc() to skip PMUs that don't support events in a
	 *   MEDIATED_VPMU guest, i.e. don't need to be context switched.
	 * - To indicate the start/end point of the events in a guest.  Guest
	 *   running time is deducted for host-only (exclude_guest) events.
	 */
	EVENT_GUEST	= 0x40,
	EVENT_FLAGS	= EVENT_CGROUP | EVENT_GUEST,
	/* compound helpers */
	EVENT_ALL         = EVENT_FLEXIBLE | EVENT_PINNED,
	EVENT_TIME_FROZEN = EVENT_TIME | EVENT_FROZEN,
};
/* …（同文件无关代码省略）… */
static inline void __perf_ctx_lock(struct perf_event_context *ctx)
{
	raw_spin_lock(&ctx->lock);
	WARN_ON_ONCE(ctx->is_active & EVENT_FROZEN);
}
/* …（同文件无关代码省略）… */
static void perf_ctx_lock(struct perf_cpu_context *cpuctx,
			  struct perf_event_context *ctx)
{
	__perf_ctx_lock(&cpuctx->ctx);
	if (ctx)
		__perf_ctx_lock(ctx);
}
/* …（同文件无关代码省略）… */
static inline void __perf_ctx_unlock(struct perf_event_context *ctx)
{
	/*
	 * If ctx_sched_in() didn't again set any ALL flags, clean up
	 * after ctx_sched_out() by clearing is_active.
	 */
	if (ctx->is_active & EVENT_FROZEN) {
		if (!(ctx->is_active & EVENT_ALL))
			ctx->is_active = 0;
		else
			ctx->is_active &= ~EVENT_FROZEN;
	}
	raw_spin_unlock(&ctx->lock);
}
/* …（同文件无关代码省略）… */
static void perf_ctx_unlock(struct perf_cpu_context *cpuctx,
			    struct perf_event_context *ctx)
{
	if (ctx)
		__perf_ctx_unlock(ctx);
	__perf_ctx_unlock(&cpuctx->ctx);
}
/* …（同文件无关代码省略）… */
#define TASK_TOMBSTONE ((void *)-1L)
/* …（同文件无关代码省略）… */
struct event_function_struct {
	struct perf_event *event;
	event_f func;
	void *data;
};
/* …（同文件无关代码省略）… */
static int event_function(void *info)
{
	struct event_function_struct *efs = info;
	struct perf_event *event = efs->event;
	struct perf_event_context *ctx = event->ctx;
	struct perf_cpu_context *cpuctx = this_cpu_ptr(&perf_cpu_context);
	struct perf_event_context *task_ctx = cpuctx->task_ctx;
	int ret = 0;

	lockdep_assert_irqs_disabled();

	perf_ctx_lock(cpuctx, task_ctx);
	/*
	 * Since we do the IPI call without holding ctx->lock things can have
	 * changed, double check we hit the task we set out to hit.
	 */
	if (ctx->task) {
		if (ctx->task != current) {
			ret = -ESRCH;
			goto unlock;
		}

		/*
		 * We only use event_function_call() on established contexts,
		 * and event_function() is only ever called when active (or
		 * rather, we'll have bailed in task_function_call() or the
		 * above ctx->task != current test), therefore we must have
		 * ctx->is_active here.
		 */
		WARN_ON_ONCE(!ctx->is_active);
		/*
		 * And since we have ctx->is_active, cpuctx->task_ctx must
		 * match.
		 */
		WARN_ON_ONCE(task_ctx != ctx);
	} else {
		WARN_ON_ONCE(&cpuctx->ctx != ctx);
	}

	efs->func(event, cpuctx, ctx, efs->data);
unlock:
	perf_ctx_unlock(cpuctx, task_ctx);

	return ret;
}
/* …（同文件无关代码省略）… */
		.func = func,
		.data = data,
	};

	if (!event->parent) {
		/*
/* …（同文件无关代码省略）… */
		return;

again:
	if (!task_function_call(task, event_function, &efs))
		return;

	local_irq_disable();
	cpuctx = this_cpu_ptr(&perf_cpu_context);
	perf_ctx_lock(cpuctx, ctx);
	/*
	 * Reload the task pointer, it might have been changed by
	 * a concurrent perf_event_context_sched_out().
	 */
	task = ctx->task;
	if (task == TASK_TOMBSTONE)
		goto unlock;
	if (ctx->is_active) {
		perf_ctx_unlock(cpuctx, ctx);
		local_irq_enable();
		goto again;
	}
	func(event, NULL, ctx, data);
unlock:
	perf_ctx_unlock(cpuctx, ctx);
	local_irq_enable();
}

/*
/* …（同文件无关代码省略）… */
static __always_inline bool is_guest_mediated_pmu_loaded(void)
{
	return __this_cpu_read(guest_ctx_loaded);
}
/* …（同文件无关代码省略）… */
static inline u64 perf_clock(void)
{
	return local_clock();
}
/* …（同文件无关代码省略）… */
static void
perf_event_set_state(struct perf_event *event, enum perf_event_state state)
{
	if (event->state == state)
		return;

	perf_event_update_time(event);
	/*
	 * If a group leader gets enabled/disabled all its siblings
	 * are affected too.
	 */
	if ((event->state < 0) ^ (state < 0))
		perf_event_update_sibling_time(event);

	WRITE_ONCE(event->state, state);
}
/* …（同文件无关代码省略）… */
#define __store_release(ptr, val)					\
do {									\
	barrier();							\
	WRITE_ONCE(*(ptr), (val));					\
} while (0)
/* …（同文件无关代码省略）… */
	___p;								\
})

static bool perf_skip_pmu_ctx(struct perf_event_pmu_context *pmu_ctx,
			      enum event_type_t event_type)
{
	if ((event_type & EVENT_CGROUP) && !pmu_ctx->nr_cgroups)
		return true;
	if ((event_type & EVENT_GUEST) &&
	    !(pmu_ctx->pmu->capabilities & PERF_PMU_CAP_MEDIATED_VPMU))
		return true;
	return false;
}

#define for_each_epc(_epc, _ctx, _pmu, _event_type)			\
	list_for_each_entry(_epc, &((_ctx)->pmu_ctx_list), pmu_ctx_entry) \
		if (perf_skip_pmu_ctx(_epc, _event_type))		\
			continue;					\
		else if (_pmu && _epc->pmu != _pmu)			\
			continue;					\
/* …（同文件无关代码省略）… */
{
	struct perf_event_pmu_context *pmu_ctx;

	for_each_epc(pmu_ctx, ctx, NULL, event_type)
		perf_pmu_disable(pmu_ctx->pmu);
}

static void perf_ctx_enable(struct perf_event_context *ctx,
			    enum event_type_t event_type)
{
	struct perf_event_pmu_context *pmu_ctx;

	for_each_epc(pmu_ctx, ctx, NULL, event_type)
		perf_pmu_enable(pmu_ctx->pmu);
}

static void ctx_sched_out(struct perf_event_context *ctx, struct pmu *pmu, enum event_type_t event_type);
/* …（同文件无关代码省略）… */
static inline void update_perf_time_ctx(struct perf_time_ctx *time, u64 now, bool adv)
{
	if (adv)
		time->time += now - time->stamp;
	time->stamp = now;

	/*
	 * The above: time' = time + (now - timestamp), can be re-arranged
	 * into: time` = now + (time - timestamp), which gives a single value
	 * offset to compute future time without locks on.
	 *
	 * See perf_event_time_now(), which can be used from NMI context where
	 * it's (obviously) not possible to acquire ctx->lock in order to read
	 * both the above values in a consistent manner.
	 */
	WRITE_ONCE(time->offset, time->time - time->stamp);
}
/* …（同文件无关代码省略）… */
static inline void __update_cgrp_guest_time(struct perf_cgroup_info *info, u64 now, bool adv)
{
	update_perf_time_ctx(&info->timeguest, now, adv);
}
/* …（同文件无关代码省略）… */
static inline void update_cgrp_time(struct perf_cgroup_info *info, u64 now)
{
	update_perf_time_ctx(&info->time, now, true);
	if (is_guest_mediated_pmu_loaded())
		__update_cgrp_guest_time(info, now, true);
}
/* …（同文件无关代码省略）… */
static inline void update_cgrp_time_from_cpuctx(struct perf_cpu_context *cpuctx, bool final)
{
	struct perf_cgroup *cgrp = cpuctx->cgrp;
	struct cgroup_subsys_state *css;
	struct perf_cgroup_info *info;

	if (cgrp) {
		u64 now = perf_clock();

		for (css = &cgrp->css; css; css = css->parent) {
			cgrp = container_of(css, struct perf_cgroup, css);
			info = this_cpu_ptr(cgrp->info);

			update_cgrp_time(info, now);
			if (final)
				__store_release(&info->active, 0);
		}
	}
}
/* …（同文件无关代码省略）… */
static inline void
perf_cgroup_set_timestamp(struct perf_cpu_context *cpuctx, bool guest)
{
	struct perf_event_context *ctx = &cpuctx->ctx;
	struct perf_cgroup *cgrp = cpuctx->cgrp;
	struct perf_cgroup_info *info;
	struct cgroup_subsys_state *css;

	/*
	 * ctx->lock held by caller
	 * ensure we do not access cgroup data
	 * unless we have the cgroup pinned (css_get)
	 */
	if (!cgrp)
		return;

	WARN_ON_ONCE(!ctx->nr_cgroups);

	for (css = &cgrp->css; css; css = css->parent) {
		cgrp = container_of(css, struct perf_cgroup, css);
		info = this_cpu_ptr(cgrp->info);
		if (guest) {
			__update_cgrp_guest_time(info, ctx->time.stamp, false);
		} else {
			update_perf_time_ctx(&info->time, ctx->time.stamp, false);
			__store_release(&info->active, 1);
		}
	}
}
/* …（同文件无关代码省略）… */
static inline void
perf_cgroup_event_disable(struct perf_event *event, struct perf_event_context *ctx)
{
	struct perf_cpu_context *cpuctx;

	if (!is_cgroup_event(event))
		return;

	event->pmu_ctx->nr_cgroups--;

	/*
	 * Because cgroup events are always per-cpu events,
	 * @ctx == &cpuctx->ctx.
	 */
	cpuctx = container_of(ctx, struct perf_cpu_context, ctx);

	if (--ctx->nr_cgroups)
		return;

	cpuctx->cgrp = NULL;
}
/* …（同文件无关代码省略）… */
static __always_inline struct perf_cpu_pmu_context *this_cpc(struct pmu *pmu)
{
	return *this_cpu_ptr(pmu->cpu_pmu_context);
}
/* …（同文件无关代码省略）… */
void perf_pmu_disable(struct pmu *pmu)
{
	int *count = &this_cpc(pmu)->pmu_disable_count;
	if (!(*count)++)
		pmu->pmu_disable(pmu);
}
/* …（同文件无关代码省略）… */
void perf_pmu_enable(struct pmu *pmu)
{
	int *count = &this_cpc(pmu)->pmu_disable_count;
	if (!--(*count))
		pmu->pmu_enable(pmu);
}
/* …（同文件无关代码省略）… */
static void perf_assert_pmu_disabled(struct pmu *pmu)
{
	int *count = &this_cpc(pmu)->pmu_disable_count;
	WARN_ON_ONCE(*count == 0);
}
/* …（同文件无关代码省略）… */
static u64 primary_event_id(struct perf_event *event)
{
	u64 id = event->id;

	if (event->parent)
		id = event->parent->id;

	return id;
}
/* …（同文件无关代码省略）… */
static void __update_context_time(struct perf_event_context *ctx, bool adv)
{
	lockdep_assert_held(&ctx->lock);

	update_perf_time_ctx(&ctx->time, perf_clock(), adv);
}
/* …（同文件无关代码省略）… */
static void __update_context_guest_time(struct perf_event_context *ctx, bool adv)
{
	lockdep_assert_held(&ctx->lock);

	/* must be called after __update_context_time(); */
	update_perf_time_ctx(&ctx->timeguest, ctx->time.stamp, adv);
}
/* …（同文件无关代码省略）… */
static void update_context_time(struct perf_event_context *ctx)
{
	__update_context_time(ctx, true);
	if (is_guest_mediated_pmu_loaded())
		__update_context_guest_time(ctx, true);
}
/* …（同文件无关代码省略）… */
static void
add_event_to_groups(struct perf_event *event, struct perf_event_context *ctx)
{
	struct perf_event_groups *groups;

	groups = get_event_groups(event, ctx);
	perf_event_groups_insert(groups, event);
}
/* …（同文件无关代码省略）… */
static void perf_event__header_size(struct perf_event *event)
{
	event->read_size =
		__perf_event_read_size(event->attr.read_format,
				       event->group_leader->nr_siblings);
	__perf_event_header_size(event, event->attr.sample_type);
}
/* …（同文件无关代码省略）… */
static inline struct list_head *get_event_list(struct perf_event *event)
{
	return event->attr.pinned ? &event->pmu_ctx->pinned_active :
				    &event->pmu_ctx->flexible_active;
}
/* …（同文件无关代码省略）… */
static void perf_promote_sibling_to_leader(struct perf_event *sibling,
					   struct perf_event_context *ctx,
					   int group_caps)
{
	/*
	 * Events that have PERF_EV_CAP_SIBLING require being part of
	 * a group and cannot exist on their own, schedule them out
	 * and move them into the ERROR state. Also see
	 * _perf_event_enable(), it will not be able to recover this
	 * ERROR state.
	 */
	if (sibling->event_caps & PERF_EV_CAP_SIBLING)
		__event_disable(sibling, ctx, PERF_EVENT_STATE_ERROR);

	sibling->group_leader = sibling;
	sibling->group_caps = group_caps;

	if (sibling->attach_state & PERF_ATTACH_CONTEXT) {
		add_event_to_groups(sibling, ctx);

		if (sibling->state == PERF_EVENT_STATE_ACTIVE)
			list_add_tail(&sibling->active_list, get_event_list(sibling));
	}

	perf_event__header_size(sibling);
}
/* …（同文件无关代码省略）… */
	list_for_each_entry_safe(sibling, tmp, &event->sibling_list, sibling_list) {
		list_del_init(&sibling->sibling_list);

		/* Inherit group flags from the previous leader */
		perf_promote_sibling_to_leader(sibling, ctx, event->group_caps);

		WARN_ON_ONCE(sibling->ctx != event->ctx);
	}
/* …（同文件无关代码省略）… */
static inline bool is_event_in_freq_mode(struct perf_event *event)
{
	return event->attr.freq && event->attr.sample_freq;
}
/* …（同文件无关代码省略）… */
static void
event_sched_out(struct perf_event *event, struct perf_event_context *ctx)
{
	struct perf_event_pmu_context *epc = event->pmu_ctx;
	struct perf_cpu_pmu_context *cpc = this_cpc(epc->pmu);
	enum perf_event_state state = PERF_EVENT_STATE_INACTIVE;

	// XXX cpc serialization, probably per-cpu IRQ disabled

	WARN_ON_ONCE(event->ctx != ctx);
	lockdep_assert_held(&ctx->lock);

	if (event->state != PERF_EVENT_STATE_ACTIVE)
		return;

	/*
	 * Asymmetry; we only schedule events _IN_ through ctx_sched_in(), but
	 * we can schedule events _OUT_ individually through things like
	 * __perf_remove_from_context().
	 */
	list_del_init(&event->active_list);

	perf_pmu_disable(event->pmu);

	event->pmu->del(event, 0);
	event->oncpu = -1;

	if (event->pending_disable) {
		event->pending_disable = 0;
		perf_cgroup_event_disable(event, ctx);
		state = PERF_EVENT_STATE_OFF;
	}

	perf_event_set_state(event, state);

	if (!is_software_event(event))
		cpc->active_oncpu--;
	if (is_event_in_freq_mode(event)) {
		ctx->nr_freq--;
		epc->nr_freq--;
	}
	if (event->attr.exclusive || !cpc->active_oncpu)
		cpc->exclusive = 0;

	perf_pmu_enable(event->pmu);
}
/* …（同文件无关代码省略）… */
static void
group_sched_out(struct perf_event *group_event, struct perf_event_context *ctx)
{
	struct perf_event *event;

	if (group_event->state != PERF_EVENT_STATE_ACTIVE)
		return;

	perf_assert_pmu_disabled(group_event->pmu_ctx->pmu);

	event_sched_out(group_event, ctx);

	/*
	 * Schedule out siblings (if any):
	 */
	for_each_sibling_event(event, group_event)
		event_sched_out(event, ctx);
}
/* …（同文件无关代码省略）… */
static inline void
__ctx_time_update(struct perf_cpu_context *cpuctx, struct perf_event_context *ctx,
		  bool final, enum event_type_t event_type)
{
	if (ctx->is_active & EVENT_TIME) {
		if (ctx->is_active & EVENT_FROZEN)
			return;

		update_context_time(ctx);
		/* vPMU should not stop time */
		update_cgrp_time_from_cpuctx(cpuctx, !(event_type & EVENT_GUEST) && final);
	}
}
/* …（同文件无关代码省略）… */
static void __event_disable(struct perf_event *event,
			    struct perf_event_context *ctx,
			    enum perf_event_state state)
{
	event_sched_out(event, ctx);
	if (event->state > PERF_EVENT_STATE_OFF)
		perf_cgroup_event_disable(event, ctx);
	perf_event_set_state(event, min(event->state, state));
}
/* …（同文件无关代码省略）… */
static void perf_event_modify_copy_attr(struct perf_event_attr *to,
					const struct perf_event_attr *from)
{
	to->sig_data = from->sig_data;
}
/* …（同文件无关代码省略）… */
	list_for_each_entry(child, &event->child_list, child_list) {
		perf_event_modify_copy_attr(&child->attr, attr);
		err = func(child, attr);
		if (err)
			goto out;
	}
/* …（同文件无关代码省略）… */
static void __pmu_ctx_sched_out(struct perf_event_pmu_context *pmu_ctx,
				enum event_type_t event_type)
{
	struct perf_event_context *ctx = pmu_ctx->ctx;
	struct perf_event *event, *tmp;
	struct pmu *pmu = pmu_ctx->pmu;

	if (ctx->task && !(ctx->is_active & EVENT_ALL)) {
		struct perf_cpu_pmu_context *cpc = this_cpc(pmu);

		WARN_ON_ONCE(cpc->task_epc && cpc->task_epc != pmu_ctx);
		cpc->task_epc = NULL;
	}

	if (!(event_type & EVENT_ALL))
		return;

	perf_pmu_disable(pmu);
	if (event_type & EVENT_PINNED) {
		list_for_each_entry_safe(event, tmp,
					 &pmu_ctx->pinned_active,
					 active_list)
			group_sched_out(event, ctx);
	}

	if (event_type & EVENT_FLEXIBLE) {
		list_for_each_entry_safe(event, tmp,
					 &pmu_ctx->flexible_active,
					 active_list)
			group_sched_out(event, ctx);
		/*
		 * Since we cleared EVENT_FLEXIBLE, also clear
		 * rotate_necessary, is will be reset by
		 * ctx_flexible_sched_in() when needed.
		 */
		pmu_ctx->rotate_necessary = 0;
	}
	perf_pmu_enable(pmu);
}
/* …（同文件无关代码省略）… */
static void
ctx_sched_out(struct perf_event_context *ctx, struct pmu *pmu, enum event_type_t event_type)
{
	struct perf_cpu_context *cpuctx = this_cpu_ptr(&perf_cpu_context);
	enum event_type_t active_type = event_type & ~EVENT_FLAGS;
	struct perf_event_pmu_context *pmu_ctx;
	int is_active = ctx->is_active;


	lockdep_assert_held(&ctx->lock);

	if (likely(!ctx->nr_events)) {
		/*
		 * See __perf_remove_from_context().
		 */
		WARN_ON_ONCE(ctx->is_active);
		if (ctx->task)
			WARN_ON_ONCE(cpuctx->task_ctx);
		return;
	}

	/*
	 * Always update time if it was set; not only when it changes.
	 * Otherwise we can 'forget' to update time for any but the last
	 * context we sched out. For example:
	 *
	 *   ctx_sched_out(.event_type = EVENT_FLEXIBLE)
	 *   ctx_sched_out(.event_type = EVENT_PINNED)
	 *
	 * would only update time for the pinned events.
	 */
	__ctx_time_update(cpuctx, ctx, ctx == &cpuctx->ctx, event_type);

	/*
	 * CPU-release for the below ->is_active store,
	 * see __load_acquire() in perf_event_time_now()
	 */
	barrier();
	ctx->is_active &= ~active_type;

	if (!(ctx->is_active & EVENT_ALL)) {
		/*
		 * For FROZEN, preserve TIME|FROZEN such that perf_event_time_now()
		 * does not observe a hole. perf_ctx_unlock() will clean up.
		 */
		if (ctx->is_active & EVENT_FROZEN)
			ctx->is_active &= EVENT_TIME_FROZEN;
		else
			ctx->is_active = 0;
	}

	if (ctx->task) {
		WARN_ON_ONCE(cpuctx->task_ctx != ctx);
		if (!(ctx->is_active & EVENT_ALL))
			cpuctx->task_ctx = NULL;
	}

	if (event_type & EVENT_GUEST) {
		/*
		 * Schedule out all exclude_guest events of PMU
		 * with PERF_PMU_CAP_MEDIATED_VPMU.
		 */
		is_active = EVENT_ALL;
		__update_context_guest_time(ctx, false);
		perf_cgroup_set_timestamp(cpuctx, true);
		barrier();
	} else {
		is_active ^= ctx->is_active; /* changed bits */
	}

	for_each_epc(pmu_ctx, ctx, pmu, event_type)
		__pmu_ctx_sched_out(pmu_ctx, is_active);
}
/* …（同文件无关代码省略）… */
static inline u64 perf_event_count(struct perf_event *event, bool self)
{
	if (self)
		return local64_read(&event->count);

	return local64_read(&event->count) + atomic64_read(&event->child_count);
}
/* …（同文件无关代码省略）… */

	scoped_guard (rcu) {
		cd = rcu_dereference(p->perf_ctx_data);
		if (!cd || !refcount_dec_and_test(&cd->refcount))
			return;
	}

/* …（同文件无关代码省略）… */
	if (read_format & PERF_FORMAT_ID)
		values[n++] = primary_event_id(leader);
	if (read_format & PERF_FORMAT_LOST)
		values[n++] = atomic64_read(&leader->lost_samples);

	for_each_sibling_event(sub, leader) {
		values[n++] += perf_event_count(sub, false);
		if (read_format & PERF_FORMAT_ID)
			values[n++] = primary_event_id(sub);
		if (read_format & PERF_FORMAT_LOST)
			values[n++] = atomic64_read(&sub->lost_samples);
	}

unlock:
/* …（同文件无关代码省略）… */
	if (aux_offset < perf_data_size(rb) + PAGE_SIZE)
		return -EINVAL;

	if (aux_offset != pgoff_start << PAGE_SHIFT)
		return -EINVAL;

	/* already mapped with a different offset */
