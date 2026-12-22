// AUTO-DRAFT from postgres/postgres PR #a55b908ff946cdd3ce32c0ba8e82288af1a89b0d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
typedef wchar_t *save_locale_t;
/* …（同文件无关代码省略）… */
static void
restore_global_locale(int category, save_locale_t save)
{
#ifdef WIN32
	if (!_wsetlocale(category, save))
		pg_fatal("failed to restore old locale");
#else
	if (!setlocale(category, save))
		pg_fatal("failed to restore old locale \"%s\"", save);
#endif
	free(save);
}
/* …（同文件无关代码省略）… */
	}
}

/* Hack to suppress a warning about %x from some versions of gcc */
static inline size_t
my_strftime(char *s, size_t max, const char *fmt, const struct tm *tm)
{
	return strftime(s, max, fmt, tm);
}

/*
 * Determine likely date order from locale
 */
/* …（同文件无关代码省略）… */
	testtime.tm_mon = 10;		/* November, should come out as "11" */
	testtime.tm_year = 133;		/* 2033 */

	res = my_strftime(buf, sizeof(buf), "%x", &testtime);

	restore_global_locale(LC_TIME, save);
