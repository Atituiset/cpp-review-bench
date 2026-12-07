// AUTO-DRAFT from torvalds/linux PR #55b53566aca7ffffa2b0447ffc02e6b1dabca634
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

static __always_inline bool is_vc2_stack(unsigned long sp)
{
	return (sp >= __this_cpu_ist_bottom_va(VC2) && sp < __this_cpu_ist_top_va(VC2));
}
/* …（同文件无关代码省略）… */
	return is_vc2_stack(sp) && !is_vc2_stack(prev_sp);
}

static bool vc_raw_handle_exception(struct pt_regs *regs, unsigned long error_code)
{
	struct ghcb_state state;
/* …（同文件无关代码省略）… */
	bool ret = true;

	ghcb = __sev_get_ghcb(&state);

	vc_ghcb_invalidate(ghcb);
	result = vc_init_em_ctxt(&ctxt, regs, error_code);
