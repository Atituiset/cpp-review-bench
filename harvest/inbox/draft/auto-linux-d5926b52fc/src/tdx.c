// AUTO-DRAFT from torvalds/linux PR #27064dd5c62946ebb7a434952cbb8168744f2896
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
  // <<< BUG ANCHOR
#define TDCALL_RETURN_CODE(a)	((a) >> 32)
#define TDCALL_INVALID_OPERAND	0xc0000100
#define TDCALL_OPERAND_BUSY	0x80000200
/* …（同文件无关代码省略）… */
#define TDREPORT_SUBTYPE_0	0
/* …（同文件无关代码省略）… */
static inline u64 tdg_vm_rd(u64 field, u64 *value)
{
	struct tdx_module_args args = {
		.rdx = field,
	};
	u64 ret;

	ret = __tdcall_ret(TDG_VM_RD, &args);
	*value = args.r8;

	return ret;
}
/* …（同文件无关代码省略）… */
int tdx_mcall_get_report0(u8 *reportdata, u8 *tdreport)
{
	struct tdx_module_args args = {
		.rcx = virt_to_phys(tdreport),
		.rdx = virt_to_phys(reportdata),
		.r8 = TDREPORT_SUBTYPE_0,
	};
	u64 ret;

	ret = __tdcall(TDG_MR_REPORT, &args);
	if (ret) {
		if (TDCALL_RETURN_CODE(ret) == TDCALL_INVALID_OPERAND)
			return -ENXIO;
		else if (TDCALL_RETURN_CODE(ret) == TDCALL_OPERAND_BUSY)
			return -EBUSY;
		return -EIO;
	}

	return 0;
}
EXPORT_SYMBOL_FOR_MODULES(tdx_mcall_get_report0, "tdx-guest");

/**
 * tdx_mcall_extend_rtmr() - Wrapper to extend RTMR registers using
/* …（同文件无关代码省略）… */
int tdx_mcall_extend_rtmr(u8 index, u8 *data)
{
	struct tdx_module_args args = {
		.rcx = virt_to_phys(data),
		.rdx = index,
	};
	u64 ret;

	ret = __tdcall(TDG_MR_RTMR_EXTEND, &args);
	if (ret) {
		if (TDCALL_RETURN_CODE(ret) == TDCALL_INVALID_OPERAND)
			return -ENXIO;
		if (TDCALL_RETURN_CODE(ret) == TDCALL_OPERAND_BUSY)
			return -EBUSY;
		return -EIO;
	}

	return 0;
}
EXPORT_SYMBOL_FOR_MODULES(tdx_mcall_extend_rtmr, "tdx-guest");

/**
 * tdx_hcall_get_quote() - Wrapper to request TD Quote using GetQuote
/* …（同文件无关代码省略）… */
u64 tdx_hcall_get_quote(void *buf, size_t size)
{
	/* Since buf is a shared memory, set the shared (decrypted) bits */
	return _tdx_hypercall(TDVMCALL_GET_QUOTE, cc_mkdec(virt_to_phys(buf)), size, 0, 0);
}
EXPORT_SYMBOL_FOR_MODULES(tdx_hcall_get_quote, "tdx-guest");

/*
 * Ask the TDX module what the largest Quote on the host platform might be.
/* …（同文件无关代码省略）… */
int tdx_get_max_quote_size(u64 *max_quote_size)
{
	u64 err;

	err = tdg_vm_rd(TDCS_QUOTE_MAX_SIZE, max_quote_size);

	/* Old modules do not support this. Tell the caller. */
	if (err)
		return -EINVAL;

	return 0;
}
EXPORT_SYMBOL_FOR_MODULES(tdx_get_max_quote_size, "tdx-guest");

/*
 * The kernel cannot handle #VEs when accessing normal kernel memory. Ensure
