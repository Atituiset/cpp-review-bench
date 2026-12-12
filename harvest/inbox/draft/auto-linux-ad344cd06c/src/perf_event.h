// AUTO-DRAFT from torvalds/linux PR #b2b9d9a90507470ef5de629a96f9ec625c7c606a

	/* Used to identify the per-cpu perf_event_pmu_context */
	unsigned int			embedded : 1;

	unsigned int			nr_events;
	unsigned int			nr_cgroups;
/* …（同文件无关代码省略）… */
	 * nr_active, and the list:
	 */
	raw_spinlock_t			lock;
	/*
	 * Protect the list of events.  Locking either mutex or lock
	 * is sufficient to ensure the list doesn't change; to change
