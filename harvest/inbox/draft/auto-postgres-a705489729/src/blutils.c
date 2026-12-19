// AUTO-DRAFT from postgres/postgres PR #f4b9d6ebb18afa3841d364b06071c5ba7f615c04
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
		.amconsistentequality = false,
		.amconsistentordering = false,
		.amcanbackward = false,
		.amcanunique = false,
		.amcanmulticol = true,
		.amoptionalkey = true,
/* …（同文件无关代码省略）… */
		.amadjustmembers = NULL,
		.ambeginscan = blbeginscan,
		.amrescan = blrescan,
		.amgettuple = NULL,
		.amgetbitmap = blgetbitmap,
		.amendscan = blendscan,
		.ammarkpos = NULL,
		.amrestrpos = NULL,
		.amestimateparallelscan = NULL,
		.aminitparallelscan = NULL,
		.amparallelrescan = NULL,
