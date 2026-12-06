// AUTO-DRAFT from torvalds/linux PR #d14d00a5fea1ee2540be6a2238314b7ba1e41f86
	// Retrieve noncontiguous pages. The descriptors for 1394 OHCI isochronous DMA contexts
	// have a set of address and length per each, while the reason to use pages is the
	// convenience to map them into virtual address space of user process.
	unsigned long nr_populated = alloc_pages_bulk(GFP_KERNEL | GFP_DMA32 | __GFP_ZERO,  // <<< BUG ANCHOR
						      page_count, page_array);
	if (nr_populated != page_count) {
		// Assuming the above call fills page_array sequentially from the beginning.
		release_pages(page_array, nr_populated);
