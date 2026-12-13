// AUTO-DRAFT from torvalds/linux PR #4fa83c0b9e5f92462c01baa12a382bb9da289bbd
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define KPROBE_HASH_BITS 6
#define KPROBE_TABLE_SIZE (1 << KPROBE_HASH_BITS)
/* …（同文件无关代码省略）… */
static inline void set_kprobe_instance(struct kprobe *kp)
{
	__this_cpu_write(kprobe_instance, kp);
}
/* …（同文件无关代码省略）… */
static inline void reset_kprobe_instance(void)
{
	__this_cpu_write(kprobe_instance, NULL);
}
/* …（同文件无关代码省略）… */
struct kprobe *get_kprobe(void *addr)
{
	struct hlist_head *head;
	struct kprobe *p;

	head = &kprobe_table[hash_ptr(addr, KPROBE_HASH_BITS)];
	hlist_for_each_entry_rcu(p, head, hlist,
				 lockdep_is_held(&kprobe_mutex)) {
		if (p->addr == addr)
			return p;
	}

	return NULL;
}
/* …（同文件无关代码省略）… */
static inline bool kprobe_aggrprobe(struct kprobe *p)
{
	return p->pre_handler == aggr_pre_handler;
}
/* …（同文件无关代码省略）… */
static inline bool kprobe_unused(struct kprobe *p)
{
	return kprobe_aggrprobe(p) && kprobe_disabled(p) &&
	       list_empty(&p->list);
}
/* …（同文件无关代码省略）… */
#define OPTPROBE_GEN_MAX 2
/* …（同文件无关代码省略）… */
struct optprobe_generation {
	/* Probes waiting for grace period to drain tasks from original text */
	struct list_head optimizing_list;
	/* Probes queued for batch unoptimization upon dispatch */
	struct list_head unoptimizing_list;
	/* In-use probes waiting for grace period to drain optinsn slot */
	struct list_head cooling_list;
	/* Unused probes unhashed and waiting for batch release */
	struct list_head freeing_list;
	/* Tasks RCU callback head for asynchronous waiting */
	struct rcu_head rcu;
	/* True if dispatched and awaiting Tasks RCU callback */
	bool in_flight;
	/* True when Tasks RCU callback has fired and ready to finalize */
	bool ready;
};
/* …（同文件无关代码省略）… */
static void kick_kprobe_optimizer(void)
{
	lockdep_assert_held(&kprobe_mutex);
	if (atomic_cmpxchg(&optimizer_state,
		OPTIMIZER_ST_IDLE, OPTIMIZER_ST_KICKED) == OPTIMIZER_ST_IDLE)
		wake_up(&kprobe_optimizer_wait);
}

static void wait_for_kprobe_optimizer_locked(void)
{
	lockdep_assert_held(&kprobe_mutex);
/* …（同文件无关代码省略）… */
bool optprobe_queued_unopt(struct optimized_kprobe *op)
{
	struct optimized_kprobe *_op;
	int i;

	for (i = 0; i < OPTPROBE_GEN_MAX; i++) {
		list_for_each_entry(_op, &optprobe_gens[i].unoptimizing_list, list) {
			if (op == _op)
				return true;
		}
	}

	return false;
}
/* …（同文件无关代码省略）… */
static bool optprobe_queued_freeing(struct optimized_kprobe *op)
{
	struct optimized_kprobe *_op;
	int i;

	for (i = 0; i < OPTPROBE_GEN_MAX; i++) {
		list_for_each_entry(_op, &optprobe_gens[i].freeing_list, list) {
			if (op == _op)
				return true;
		}
	}

	return false;
}
/* …（同文件无关代码省略）… */
static bool optprobe_queued_cooling(struct optimized_kprobe *op)
{
	struct optimized_kprobe *_op;
	int i;

	for (i = 0; i < OPTPROBE_GEN_MAX; i++) {
		list_for_each_entry(_op, &optprobe_gens[i].cooling_list, list) {
			if (op == _op)
				return true;
		}
	}

	return false;
}
/* …（同文件无关代码省略）… */
static void force_unoptimize_kprobe(struct optimized_kprobe *op)
{
	lockdep_assert_cpus_held();
	arch_unoptimize_kprobe(op);
	op->kp.flags &= ~KPROBE_FLAG_OPTIMIZED;
}
/* …（同文件无关代码省略）… */
static bool unoptimize_kprobe(struct kprobe *p, bool force)
{
	struct optprobe_generation *cur;
	struct optimized_kprobe *op;
	bool disarmed = false;

	if (!kprobe_aggrprobe(p) || kprobe_disarmed(p))
		return false; /* This is not an optprobe nor optimized */

	op = container_of(p, struct optimized_kprobe, kp);
	cur = &optprobe_gens[optprobe_cur_gen];

	if (!list_empty(&op->list)) {
		if (optprobe_queued_unopt(op)) {
			/* Queued in unoptimizing queue */
			if (force) {
				/*
				 * Forcibly unoptimize the kprobe here, and queue it
				 * for cooling down (or freeing if unused).
				 */
				force_unoptimize_kprobe(op);
				/*
				 * Disarm probes if marked disabled (or globally
				 * disarmed, excluding trampoline kprobes) and
				 * not gone.
				 */
				if ((kprobe_disabled(&op->kp) ||
				     (kprobes_all_disarmed &&
				      !arch_trampoline_kprobe(&op->kp))) &&
				    !kprobe_gone(&op->kp)) {
					arch_disarm_kprobe(&op->kp);
					disarmed = true;
				}
				if (kprobe_unused(&op->kp)) {
					hlist_del_init_rcu(&op->kp.hlist);
					list_move(&op->list, &cur->freeing_list);
				} else {
					list_move(&op->list, &cur->cooling_list);
				}
				kick_kprobe_optimizer();
			}
		} else if (optprobe_queued_cooling(op)) {
			if (force && kprobe_unused(&op->kp)) {
				/*
				 * Already unoptimized, move to freeing list for
				 * release afterwards.
				 */
				if (!kprobe_gone(&op->kp)) {
					arch_disarm_kprobe(&op->kp);
					disarmed = true;
				}
				hlist_del_init_rcu(&op->kp.hlist);
				list_move(&op->list, &cur->freeing_list);
				kick_kprobe_optimizer();
			}
		} else if (!optprobe_queued_freeing(op)) {
			/*
			 * Dequeue from the optimizing queue. Because
			 * KPROBE_FLAG_OPTIMIZED was already set, tasks may
			 * have been redirected to the detour buffer via
			 * setup_detour_execution(). Move to cooling_list so
			 * the detour buffer is not freed before a Tasks RCU
			 * grace period completes.
			 */
			op->kp.flags &= ~KPROBE_FLAG_OPTIMIZED;
			list_move(&op->list, &cur->cooling_list);
			kick_kprobe_optimizer();
		}
		return disarmed;
	}

	if (!kprobe_optimized(p))
		return false;

	/* Optimized kprobe case */
	if (force) {
		/* Forcibly update the code: this is a special case */
		force_unoptimize_kprobe(op);
		list_add(&op->list, &cur->cooling_list);
	} else {
		list_add(&op->list, &cur->unoptimizing_list);
	}
	kick_kprobe_optimizer();
	return false;
}
/* …（同文件无关代码省略）… */
#define __arm_kprobe(p)				arch_arm_kprobe(p)
/* …（同文件无关代码省略）… */
#define kprobe_disarmed(p)			kprobe_disabled(p)
#define wait_for_kprobe_optimizer_locked()			\
	lockdep_assert_held(&kprobe_mutex)

static inline bool unoptimize_kprobe(struct kprobe *p, bool force)
{
	return false;
/* …（同文件无关代码省略）… */
static int __arm_kprobe_ftrace(struct kprobe *p, struct ftrace_ops *ops,
			       int *cnt)
{
	int ret;

	lockdep_assert_held(&kprobe_mutex);

	ret = ftrace_set_filter_ip(ops, (unsigned long)p->addr, 0, 0);
	if (ret < 0)
		return ret;

	if (*cnt == 0) {
		ret = register_ftrace_function(ops);
		if (ret < 0) {
			/*
			 * At this point, sinec ops is not registered, we should be sefe from
			 * registering empty filter.
			 */
			ftrace_set_filter_ip(ops, (unsigned long)p->addr, 1, 0);
			return ret;
		}
	}

	(*cnt)++;
	return ret;
}
/* …（同文件无关代码省略）… */
static int arm_kprobe_ftrace(struct kprobe *p)
{
	bool ipmodify = (p->post_handler != NULL);

	return __arm_kprobe_ftrace(p,
		ipmodify ? &kprobe_ipmodify_ops : &kprobe_ftrace_ops,
		ipmodify ? &kprobe_ipmodify_enabled : &kprobe_ftrace_enabled);
}
/* …（同文件无关代码省略）… */
static int arm_kprobe(struct kprobe *kp)
{
	if (unlikely(kprobe_ftrace(kp)))
		return arm_kprobe_ftrace(kp);

	guard(cpus_read_lock)();
	guard(mutex)(&text_mutex);
	__arm_kprobe(kp);
	return 0;
}
/* …（同文件无关代码省略）… */
static int aggr_pre_handler(struct kprobe *p, struct pt_regs *regs)
{
	struct kprobe *kp;

	list_for_each_entry_rcu(kp, &p->list, list) {
		if (kp->pre_handler && likely(!kprobe_disabled(kp))) {
			set_kprobe_instance(kp);
			if (kp->pre_handler(kp, regs))
				return 1;
		}
		reset_kprobe_instance();
	}
	return 0;
}
/* …（同文件无关代码省略）… */
static struct kprobe *__get_valid_kprobe_at(struct kprobe *p, kprobe_opcode_t *addr)
{
	struct hlist_head *head;
	struct kprobe *ap, *list_p;

	lockdep_assert_held(&kprobe_mutex);

	if (unlikely(!addr))
		return NULL;

	head = &kprobe_table[hash_ptr(addr, KPROBE_HASH_BITS)];
	hlist_for_each_entry_rcu(ap, head, hlist,
				 lockdep_is_held(&kprobe_mutex)) {
		if (ap == p) {
			p->addr = addr;
			return ap;
		}
		if (ap->addr == addr && kprobe_aggrprobe(ap)) {
			list_for_each_entry(list_p, &ap->list, list) {
				if (list_p == p) {
					p->addr = addr;
					return ap;
				}
			}
		}
	}

	return NULL;
}
/* …（同文件无关代码省略）… */
static inline struct kprobe *__get_valid_kprobe(struct kprobe *p)
{
	return __get_valid_kprobe_at(p, p->addr);
}
/* …（同文件无关代码省略）… */

	guard(mutex)(&kprobe_mutex);

	old_p = get_kprobe(p->addr);
	if (old_p)
		/* Since this may unoptimize 'old_p', locking 'text_mutex'. */
/* …（同文件无关代码省略）… */

	guard(mutex)(&kprobe_mutex);

	/* Check whether specified probe is valid. */
	p = __get_valid_kprobe(kp);
	if (unlikely(p == NULL))
/* …（同文件无关代码省略）… */
	if (p != kp)
		kp->flags &= ~KPROBE_FLAG_DISABLED;

	if (!kprobes_all_disarmed && kprobe_disabled(p)) {
		p->flags &= ~KPROBE_FLAG_DISABLED;
		ret = arm_kprobe(p);
		if (ret) {
			p->flags |= KPROBE_FLAG_DISABLED;
			if (p != kp)
				kp->flags |= KPROBE_FLAG_DISABLED;
		}
	}
	return ret;
/* …（同文件无关代码省略）… */
static int arm_all_kprobes(void)
{
	struct hlist_head *head;
	struct kprobe *p;
	unsigned int i, total = 0, errors = 0;
	int err, ret = 0;

	guard(mutex)(&kprobe_mutex);

	/* If kprobes are armed, just return */
	if (!kprobes_all_disarmed)
		return 0;

	/*
	 * optimize_kprobe() called by arm_kprobe() checks
	 * kprobes_all_disarmed, so set kprobes_all_disarmed before
	 * arm_kprobe.
	 */
	kprobes_all_disarmed = false;
	/* Arming kprobes doesn't optimize kprobe itself */
	for (i = 0; i < KPROBE_TABLE_SIZE; i++) {
		head = &kprobe_table[i];
		/* Arm all kprobes on a best-effort basis */
		hlist_for_each_entry(p, head, hlist) {
			if (!kprobe_disabled(p)) {
				err = arm_kprobe(p);
				if (err)  {
					errors++;
					ret = err;
				}
				total++;
			}
		}
	}

	if (errors)
		pr_warn("Kprobes globally enabled, but failed to enable %d out of %d probes. Please check which kprobes are kept disabled via debugfs.\n",
			errors, total);
	else
		pr_info("Kprobes globally enabled\n");

	return ret;
}
/* …（同文件无关代码省略）… */
		}
	}

	if (errors)
		pr_warn("Kprobes globally disabled, but failed to disable %d out of %d probes. Please check which kprobes are kept enabled via debugfs.\n",
			errors, total);
/* …（同文件无关代码省略）… */
	return ret;
}

static int kprobes_enabled_set(void *data, u64 val)
{
	if (val)
		return arm_all_kprobes();
