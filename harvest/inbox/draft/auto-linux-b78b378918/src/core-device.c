// AUTO-DRAFT from torvalds/linux PR #d14d00a5fea1ee2540be6a2238314b7ba1e41f86
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR

	device->max_speed = speed;

	old_rom = device->config_rom;
	new_rom = kmemdup(rom, length * 4, GFP_KERNEL);
	if (new_rom == NULL)
		return -ENOMEM;

	scoped_guard(rwsem_write, &fw_device_rwsem) {
		device->config_rom = new_rom;
		device->config_rom_length = length;
	}
