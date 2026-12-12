// AUTO-DRAFT from torvalds/linux PR #368c8aaaef5e76664339c54d364cd65e0a1970b0
	sa->period_contrib = delta;
  // <<< BUG ANCHOR
	if (load)
		sa->load_sum += load * contrib;
	if (runnable)
		sa->runnable_sum += runnable * contrib << SCHED_CAPACITY_SHIFT;
	if (running)
		sa->util_sum += contrib << SCHED_CAPACITY_SHIFT;
