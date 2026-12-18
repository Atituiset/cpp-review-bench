// AUTO-DRAFT from torvalds/linux PR #93204efc930bd7e1d6c4ac323e77b7d1bd856023
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
  // <<< BUG ANCHOR
extern int hw_breakpoint_slots(int type);
extern void hw_breakpoint_pmu_read(struct perf_event *bp);

bool breakpoint_handler(struct pt_regs *regs);
bool watchpoint_handler(struct pt_regs *regs);

#ifdef CONFIG_HAVE_HW_BREAKPOINT
extern void ptrace_hw_copy_thread(struct task_struct *task);
/* …（同文件无关代码省略）… */
static inline void ptrace_hw_copy_thread(struct task_struct *task)
{
}
