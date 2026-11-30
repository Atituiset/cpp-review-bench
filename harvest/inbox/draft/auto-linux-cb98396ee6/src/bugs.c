// AUTO-DRAFT from torvalds/linux PR #2b51da20dc62934a4add515a59043002f2d31d96
{
	WARN_ONCE(1, "Unpatched return thunk in use. This should not happen!\n");
}
  // <<< BUG ANCHOR
#ifdef CONFIG_MITIGATION_SRSO
/*
 * Called during exception/interrupt entry if interrupted during the
 * safe-RET sequence.  The safe-RET sequence consists of 3 instructions:
 *
 *	CALL
 *	LEA 8(%RSP), %RSP
 *	RET
 *
 * An interrupt after the CALL or after the LEA could potentially lead
 * to branch predictor poisoning and results in the sequence not being
 * able to be safely resumed.
 *
 * Therefore, modify the regs state as if the remaining part of the
 * safe-RET sequence executed so the interrupt returns back to the
 * desired return target, instead of the to the safe-RET sequence.
 */
void noinstr handle_interrupted_saferet(struct pt_regs *regs)
{
	unsigned long rip = regs->ip;

	if (rip == (unsigned long) srso_safe_ret ||
	    rip == (unsigned long) srso_alias_safe_ret) {
	    /* Modify stack pointer as if LEA executed: */
	    regs->sp += 8;
	}

	/*
	 * Adjust registers as if RET executed:
	 *
	 * 1. Read the return address off the stack and into rIP:
	 */
	regs->ip = *(unsigned long *)(regs->sp);

	/* 2. Pop rIP off the stack: */
	regs->sp += 8;
}
#endif /* CONFIG_MITIGATION_SRSO */
