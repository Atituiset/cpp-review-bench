// AUTO-DRAFT from torvalds/linux PR #2076c0591c1f232f3c1e6ce047f189bcf59610b4
	list_replace(&fence->cb_list, &cb_list);

	fence->timestamp = timestamp;
	set_bit(DMA_FENCE_FLAG_TIMESTAMP_BIT, &fence->flags);

	list_for_each_entry_safe(cur, tmp, &cb_list, node) {
