// AUTO-DRAFT from torvalds/linux PR #ecdd76e78d56d51bf195362dadf8860d861b0a35
		atomic_t tlb_flush_pending;
#ifdef CONFIG_ARCH_WANT_BATCHED_UNMAP_TLB_FLUSH
		/* See flush_tlb_batched_pending() */
		atomic_t tlb_flush_batched;  // <<< BUG ANCHOR
#endif
		struct uprobes_state uprobes_state;
#ifdef CONFIG_PREEMPT_RT
