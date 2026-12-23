// AUTO-DRAFT from torvalds/linux PR #6bec19c7f0da5a9f432e8730ce9f41c64e9b4feb
#ifdef CONFIG_CRASH_RESERVE
int __init overlaps_crashkernel(unsigned long start, unsigned long size);
extern void arch_reserve_crashkernel(void);
extern void kdump_cma_reserve(void);  // <<< BUG ANCHOR
#else
static inline void arch_reserve_crashkernel(void) {}
static inline int overlaps_crashkernel(unsigned long start, unsigned long size) { return 0; }
static inline void kdump_cma_reserve(void) { }
#endif

#if defined(CONFIG_CRASH_DUMP)
