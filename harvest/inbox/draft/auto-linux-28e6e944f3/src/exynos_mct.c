// AUTO-DRAFT from torvalds/linux PR #fbea2fe390c67ca57515fb5d13724c12bd42442d
	int nr_local;
	int ret;
  // <<< BUG ANCHOR
	nr_local = of_property_count_u32_elems(np, "samsung,local-timers");
	if (nr_local == 0)
		return -EINVAL;
	if (nr_local > 0) {
		if (nr_local > ARRAY_SIZE(local_idx))
			return -EINVAL;
