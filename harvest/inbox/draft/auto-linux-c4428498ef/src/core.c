// AUTO-DRAFT from torvalds/linux PR #6bec19c7f0da5a9f432e8730ce9f41c64e9b4feb
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR

#ifdef CONFIG_CRASH_RESERVE

static unsigned long long crashk_cma_size;

static unsigned long long __init get_crash_base(unsigned long long crash_base)
{

/* …（同文件无关代码省略）… */
void __init arch_reserve_crashkernel(void)
{
	unsigned long long crash_size, crash_base, crash_end;
	unsigned long long kernel_start, kernel_size;
	unsigned long long total_mem_sz;
	int ret;
/* …（同文件无关代码省略）… */

	/* use common parsing */
	ret = parse_crashkernel(boot_command_line, total_mem_sz, &crash_size,
				&crash_base, NULL, &crashk_cma_size, NULL);

	if (ret)
		return;
/* …（同文件无关代码省略）… */
	}

	reserve_crashkernel_generic(crash_size, crash_base, 0, false);
}

void __init kdump_cma_reserve(void)
{
	if (crashk_cma_size)
		reserve_crashkernel_cma(crashk_cma_size);
}

int __init overlaps_crashkernel(unsigned long start, unsigned long size)
{
	return (start + size) > crashk_res.start && start <= crashk_res.end;
}
