// AUTO-DRAFT from torvalds/linux PR #28a23309c8e40d651faf4cc3cc9b71458a11b987
	    key.offset == start)
		goto iterate;
  // <<< BUG ANCHOR
	/* We didn't find a perfect match, needs to go one slot back */
	if (path.slots[0] > 0) {
		btrfs_item_key_to_cpu(path.nodes[0], &key, path.slots[0]);
		if (key.objectid == ino && key.type == BTRFS_EXTENT_DATA_KEY)
			path.slots[0]--;
	}
