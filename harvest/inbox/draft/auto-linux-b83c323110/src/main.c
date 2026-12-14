// AUTO-DRAFT from torvalds/linux PR #e1a93c1918306748a44cba93fdb3acc0cbfc2c68
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
  // <<< BUG ANCHOR
			break;
		}
		printf("%s = ", key);
		if (!val || val[0] == '\0') {
			printf("\"\"\n");
			continue;
		}
/* …（同文件无关代码省略）… */
static int usage(void)
{
	printf("Usage: bootconfig [OPTIONS] <INITRD>\n"
		"Or     bootconfig <CONFIG>\n"
		" Apply, delete or show boot config to initrd.\n"
		" Options:\n"
		"		-a <config>: Apply boot config to initrd\n"
		"		-d : Delete boot config file from initrd\n"
		"		-l : list boot config in initrd or file\n"
		"		-C : render the kernel.* subtree as a flat cmdline\n"
		"		     string (suitable for embedding in a kernel image)\n"
		"		     and print it to stdout\n\n"
		" If no option is given, show the bootconfig in the given file.\n");
	return -1;
}
/* …（同文件无关代码省略）… */
		return usage();
	}

	path = argv[optind];

	if (apply)
