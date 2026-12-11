// AUTO-DRAFT from torvalds/linux PR #413d9c0d768deda43cefd1ba0d46bf2452a607d1
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
struct _gpiochip_for_each_data {
	const char **label;
	unsigned int *i;
};
/* …（同文件无关代码省略）… */
#define for_each_hwgpio_in_range(_chip, _i, _base, _size, _label)			\
	for (CLASS(_gpiochip_for_each_data, _data)(&_label, &_i);			\
	     _i < _size;								\
	     _i++, kfree(_label), _label = NULL)					\
		for_each_if(!IS_ERR(_label = gpiochip_dup_line_label(_chip, _base + _i)))

/**
