// AUTO-DRAFT from torvalds/linux PR #2e14db98ae4a46294761b35bd07689dc5467525b
		return 0;
  // <<< BUG ANCHOR
	vaddr = ioremap(pfn << PAGE_SHIFT, PAGE_SIZE);
	csize = copy_to_iter(vaddr + offset, csize, iter);
	iounmap(vaddr);

	return csize;
