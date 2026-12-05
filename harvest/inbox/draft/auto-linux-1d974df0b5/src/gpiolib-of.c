// AUTO-DRAFT from torvalds/linux PR #2076c0591c1f232f3c1e6ce047f189bcf59610b4
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

#if IS_ENABLED(CONFIG_LCD_HX8357)
		/*
		 * Himax LCD controllers used incorrectly named
		 * "gpios-reset" property and also specified wrong
		 * polarity.
		 */
		{ "himax,hx8357",	"gpios-reset",	false },
/* …（同文件无关代码省略）… */
		 */
		{ "ti,tsc2005",		"reset-gpios",	false },
#endif
#if IS_ENABLED(CONFIG_SND_SOC_WSA881X)
		/*
		 * WSA881 powerdown is always active low, but some device trees
