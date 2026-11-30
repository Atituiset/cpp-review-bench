// AUTO-DRAFT from torvalds/linux PR #945795c627313ecb805efe6d7cfce35ecfd65787

	se->exec_start = now;

	dl_server_update_idle(&rq->fair_server, delta_exec);
#ifdef CONFIG_SCHED_CLASS_EXT
	dl_server_update_idle(&rq->ext_server, delta_exec);
