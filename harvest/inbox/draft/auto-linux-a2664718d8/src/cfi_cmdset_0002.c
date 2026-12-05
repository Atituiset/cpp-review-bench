// AUTO-DRAFT from torvalds/linux PR #4c15ca1ae85c171a85383449a7b0ca38a598dcf3
  // <<< BUG ANCHOR
	/*
	 * The word count of the Write to Buffer command is a single bus
	 * word per device, so an x8 device can be told to program at most
	 * 256 bytes however large a buffer it advertises - including when
	 * several of them are interleaved on a wider bus, where CMD()
	 * replicates the count into each device's lane and it is truncated
	 * there.
	 */
	if (cfi->device_type == CFI_DEVICETYPE_X8 &&
	    cfi->cfiq->MaxBufWriteSize > 8) {
		cfi->cfiq->MaxBufWriteSize = 8;
		mtd->writebufsize = cfi_interleave(cfi) <<
