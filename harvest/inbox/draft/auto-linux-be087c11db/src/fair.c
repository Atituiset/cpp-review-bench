// AUTO-DRAFT from torvalds/linux PR #945795c627313ecb805efe6d7cfce35ecfd65787
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
{
	struct sched_entity *se = &p->se;
	bool task_throttled = flags & DEQUEUE_THROTTLE;
	int h_nr_runnable = 0;
	int h_nr_idle = task_has_idle_policy(p);
	bool dequeue = true;
