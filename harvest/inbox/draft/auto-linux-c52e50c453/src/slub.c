// AUTO-DRAFT from torvalds/linux PR #693c2e04e3f1d4c59af236e1211b7b8cb165a790
	if (ret || size <= PAGE_SIZE)
		return ret;

	/* Don't even allow crazy sizes */
	if (unlikely(size > INT_MAX)) {
		WARN_ON_ONCE(!(flags & __GFP_NOWARN));
