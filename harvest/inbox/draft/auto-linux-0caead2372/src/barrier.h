// AUTO-DRAFT from torvalds/linux PR #b83b037f934ea2bca81cc159e11e6814bb435ac7
			:"cc");			\
	__mask; })

/* Prevent speculative execution past this barrier. */
#define barrier_nospec() alternative("", "lfence", X86_FEATURE_LFENCE_RDTSC)
