// AUTO-DRAFT from torvalds/linux PR #ebcc49283d63fc02c9b5df632b6a407615f714ec
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
void arch_rethook_prepare(struct rethook_node *rhn, struct pt_regs *regs, bool mcount)
{
	rhn->frame = 0;
	rhn->ret_addr = regs->regs[1];

	/* replace return addr with trampoline */
	regs->regs[1] = (unsigned long)arch_rethook_trampoline;
}
NOKPROBE_SYMBOL(arch_rethook_prepare);

/* ASM function that handles the rethook must not be probed itself */
NOKPROBE_SYMBOL(arch_rethook_trampoline);
