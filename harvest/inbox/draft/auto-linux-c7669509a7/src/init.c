// AUTO-DRAFT from torvalds/linux PR #6bec19c7f0da5a9f432e8730ce9f41c64e9b4feb
		return;
  // <<< BUG ANCHOR
	reserve_crashkernel_generic(crash_size, crash_base, low_size, high);
	reserve_crashkernel_cma(cma_size);
}

static phys_addr_t __init max_zone_phys(phys_addr_t zone_limit)
{
	return min(zone_limit, memblock_end_of_DRAM() - 1) + 1;
}
