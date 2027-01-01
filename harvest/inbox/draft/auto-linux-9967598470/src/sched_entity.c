// AUTO-DRAFT from torvalds/linux PR #37f23d0c103e4c7baf8f1667e5e66150bbad4e5f
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR

	sched = drm_sched_pick_best(entity->sched_list, entity->num_sched_list);
	rq = sched ? sched->sched_rq[entity->rq_priority] : NULL;
	if (rq != entity->rq) {
		drm_sched_rq_remove_entity(entity->rq, entity);
		entity->rq = rq;
	}

	if (entity->num_sched_list == 1)
		entity->sched_list = NULL;

	spin_unlock(&entity->lock);
}
