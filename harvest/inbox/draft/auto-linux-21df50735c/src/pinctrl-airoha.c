// AUTO-DRAFT from torvalds/linux PR #3bd415afc7dfad9805961743430bbaf51c4cbcec
		else if (param == PIN_CONFIG_BIAS_PULL_DOWN &&
			 !(pull_down && !pull_up))
			return -EINVAL;
		else if (pull_up || pull_down)  // <<< BUG ANCHOR
			return -EINVAL;

		arg = 1;
