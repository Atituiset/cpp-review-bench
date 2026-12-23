// AUTO-DRAFT from torvalds/linux PR #d544377548e72e2c9e3e1f30121799f77030d16b
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR

static inline void pte_free_kernel(struct mm_struct *mm, pte_t *pte)
{
	pagetable_dtor_free(virt_to_ptdesc(pte));
}

extern const char bad_pmd_string[];
/* …（同文件无关代码省略）… */
{
	struct ptdesc *ptdesc = virt_to_ptdesc(pgtable);

	pagetable_dtor(ptdesc);
	pagetable_free(ptdesc);
}

/* …（同文件无关代码省略）… */

static inline void pgd_free(struct mm_struct *mm, pgd_t *pgd)
{
	pagetable_dtor_free(virt_to_ptdesc(pgd));
}

static inline pgd_t *pgd_alloc(struct mm_struct *mm)
{
	pgd_t *new_pgd;
	struct ptdesc *ptdesc = pagetable_alloc((GFP_DMA | __GFP_NOWARN) &
			~__GFP_HIGHMEM, 0);

	if (!ptdesc)
		return NULL;
	pagetable_pgd_ctor(ptdesc);
	new_pgd = ptdesc_address(ptdesc);

	memcpy(new_pgd, swapper_pg_dir, PTRS_PER_PGD * sizeof(pgd_t));
	memset(new_pgd, 0, PAGE_OFFSET >> PGDIR_SHIFT);
	return new_pgd;
}
