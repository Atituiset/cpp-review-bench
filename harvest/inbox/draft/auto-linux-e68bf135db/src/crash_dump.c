// AUTO-DRAFT from torvalds/linux PR #2e14db98ae4a46294761b35bd07689dc5467525b
  // <<< BUG ANCHOR
	if (memblock_is_region_memory(paddr, csize)) {
		vaddr = __va(paddr);
		csize = copy_to_iter(vaddr + offset, csize, iter);
	} else {
		vaddr = ioremap_cache(paddr, PAGE_SIZE);
		csize = copy_to_iter(vaddr + offset, csize, iter);
		iounmap(vaddr);
	}
