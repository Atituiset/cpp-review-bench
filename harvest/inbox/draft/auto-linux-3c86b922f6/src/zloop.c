// AUTO-DRAFT from torvalds/linux PR #03b7d7c0643bfc79f56f3b94ba170b808d483b79
  // <<< BUG ANCHOR
	ret = vfs_getattr(&zone->file->f_path, &stat, STATX_SIZE, 0);
	if (ret < 0) {
		pr_err("%pg: Failed to get zone %u file stat (err=%d)\n",
		       zlo->disk->part0, zone_no, ret);
		set_bit(ZLOOP_ZONE_SEQ_ERROR, &zone->flags);
		return ret;
	}

	file_sectors = stat.size >> SECTOR_SHIFT;
	if (file_sectors > zlo->zone_capacity) {
		pr_err("%pg: Zone %u file too large (%llu sectors > %llu)\n",
		       zlo->disk->part0, zone_no, file_sectors,
		       zlo->zone_capacity);
		return -EINVAL;
	}

	if (!IS_ALIGNED(stat.size, zlo->block_size)) {
		pr_err("%pg: Zone %u file size (%llu) not aligned to block size %u\n",
		       zlo->disk->part0, zone_no, stat.size, zlo->block_size);
		return -EINVAL;
	}
