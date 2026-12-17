// AUTO-DRAFT from torvalds/linux PR #db76e4b3b62c3466ba829ce49da26324be6ae1f2
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
	size_t data_size = __stop_BTF_inline - __start_BTF_inline;

	if (data_size)
		sysfs_btf_add("vmlinux.inline", __start_BTF_inline, data_size, true, NULL);
#endif
	return 0;
}
