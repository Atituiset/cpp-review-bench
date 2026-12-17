// AUTO-DRAFT from torvalds/linux PR #db76e4b3b62c3466ba829ce49da26324be6ae1f2
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
		pr_warn("invalid vmlinux inline BTF link\n");
		return;
	}
	vmlinux_inline_attr = sysfs_btf_add("vmlinux.inline", NULL,
					    vmlinux_inline_link->btf_size, true,
					    vmlinux_inline_link->module_name);
	if (IS_ERR(vmlinux_inline_attr)) {
/* …（同文件无关代码省略）… */
		btf_mod->sysfs_attr = attr;

		if (relocated_inline_data) {
			char name[MODULE_NAME_LEN + sizeof(".inline")];

			snprintf(name, sizeof(name), "%s.inline", mod->name);
			attr = sysfs_btf_add(name, relocated_inline_data,
					     inline_data_size, false, NULL);
			if (IS_ERR(attr)) {
