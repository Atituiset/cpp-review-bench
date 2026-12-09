// AUTO-DRAFT from torvalds/linux PR #b83b037f934ea2bca81cc159e11e6814bb435ac7
	return mask;
}

/*
 * Ensure that reads of the counter are treated the same as memory reads
 * for the purposes of ordering by subsequent memory barriers.
