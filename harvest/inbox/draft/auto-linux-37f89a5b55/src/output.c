// AUTO-DRAFT from torvalds/linux PR #90ae4042bd9f35a9098d14b1a12a43df9b326e2b
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>


		if (len > probe_mtu)
			goto skip;
		while (len < probe_mtu) {
			size_t part = umin(probe_mtu - len, PAGE_SIZE);
