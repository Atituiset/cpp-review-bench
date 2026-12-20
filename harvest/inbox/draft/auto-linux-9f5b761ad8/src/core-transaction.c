// AUTO-DRAFT from torvalds/linux PR #89bb779f866a8a849626a6b59adc3853ea6335e0
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>

		return NULL;
	}

	request = kzalloc_flex(*request, data, DIV_ROUND_UP(length, sizeof(u32)));
	if (!request)
		return NULL;
	kref_init(&request->kref);
