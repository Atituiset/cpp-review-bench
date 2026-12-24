// AUTO-DRAFT from postgres/postgres PR #0035d0116fef964aa722397200209f050f0194f8
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>

	char	   *result;
	FILE	   *termin,
			   *termout;
#if defined(HAVE_TERMIOS_H)
	struct termios t_orig,
				t;
/* …（同文件无关代码省略）… */
		termin = stdin;
		termout = stderr;
	}

	if (!echo)
	{
