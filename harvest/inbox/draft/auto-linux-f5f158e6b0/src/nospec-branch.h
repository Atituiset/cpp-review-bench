// AUTO-DRAFT from torvalds/linux PR #2b51da20dc62934a4add515a59043002f2d31d96
# define CALL_THUNKS_DEBUG_INC_CALLS				\
	incq	PER_CPU_VAR(__x86_call_count);
/* …（同文件无关代码省略）… */
#define RESET_CALL_DEPTH_FROM_CALL				\
	movb	$0xfc, %al;					\
	shl	$56, %rax;					\
	movq	%rax, PER_CPU_VAR(__x86_call_depth);		\
	CALL_THUNKS_DEBUG_INC_CALLS
/* …（同文件无关代码省略）… */
 *
 * The Safe-RET sequence is:
 *
 * CALL
 * LEA 8(%RSP), %RSP
 * RET
 *
 * The two CMPs below check whether RIP points to after the CALL or after the
 * LEA.
 *
 * The LFENCE below is to address this particular speculation case:
 *
 * 1. Userspace runs and poisons the BTB around the safe-RET routine
 *
 * 2. Userspace triggers some kind of exception
 *
 * 3. Kernel executes error_entry() and mis-speculates the branch into thinking
 *    it actually came from kernel space
 *
 * 4. The kernel then further mis-speculates that the exception occurred due
 *    to an interrupted safe-RET
 *
 * 5. The handle_interrupted_saferet() routine speculatively executes and
 *    speculatively does a safe-RET. But this is unsafe since it was never
 *    untrained.
 *
 * The LFENCE fixes this by ensuring step 5 is never reached speculatively.
 * Note that this LFENCE only occurs if safe-RET was actually interrupted (so
 * it's outside of the normal path).
 */
#define __HANDLE_INTR_SAFERET(name, pt_regs)		\
	cmpq	$(name), RIP+pt_regs;			\  // <<< BUG ANCHOR
	jb	1f;					\
	cmpq	$(name)+5, RIP+pt_regs;			\
	ja	1f;					\
	lfence;						\
	leaq	pt_regs, %rdi;				\
	call	handle_interrupted_saferet;		\
	1:

#ifdef __ASSEMBLER__

/* …（同文件无关代码省略）… */
.macro CALL_UNTRAIN_RET
#if defined(CONFIG_MITIGATION_UNRET_ENTRY) || defined(CONFIG_MITIGATION_SRSO)
	ALTERNATIVE_2 "", "call entry_untrain_ret", X86_FEATURE_UNRET, \
		          "call srso_alias_untrain_ret", X86_FEATURE_SRSO_ALIAS
#endif
.endm

/* …（同文件无关代码省略）… */
#define UNTRAIN_RET_FROM_CALL \
	__UNTRAIN_RET X86_FEATURE_ENTRY_IBPB, __stringify(RESET_CALL_DEPTH_FROM_CALL)

.macro HANDLE_INTR_SAFERET pt_regs
#ifdef CONFIG_MITIGATION_SRSO
	ALTERNATIVE_2 "", \
	__stringify(__HANDLE_INTR_SAFERET(srso_safe_ret, \pt_regs)), X86_FEATURE_SRSO, \
	__stringify(__HANDLE_INTR_SAFERET(srso_alias_safe_ret, \pt_regs)), X86_FEATURE_SRSO_ALIAS

#endif
.endm

/* …（同文件无关代码省略）… */

void srso_safe_ret(void);
void srso_alias_safe_ret(void);
void handle_interrupted_saferet(struct pt_regs *regs);

#endif /* __ASSEMBLER__ */
