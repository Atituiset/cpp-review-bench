// AUTO-DRAFT from torvalds/linux PR #d544377548e72e2c9e3e1f30121799f77030d16b
static inline void cache_page(void *vaddr)
{
	unsigned long addr = (unsigned long)vaddr;
  // <<< BUG ANCHOR
	if (CPU_IS_040_OR_060) {
		pte_t *ptep = virt_to_kpte(addr);

		*ptep = pte_mkcache(*ptep);
	}
}
/* …（同文件无关代码省略）… */
void mmu_page_dtor(void *page)
{
	cache_page(page);
}
/* …（同文件无关代码省略）… */
		spin_unlock_bh(&ptable_lock);

		mmu_page_dtor((void *)pt_addr);
		pagetable_dtor_free(virt_to_ptdesc((void *)pt_addr));
		return 1;
	} else if (ptable_list[type].next != dp) {
		/*
