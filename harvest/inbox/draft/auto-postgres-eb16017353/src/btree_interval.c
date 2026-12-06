// AUTO-DRAFT from postgres/postgres PR #2e66cb5bdfe61c3950a9b526c4157539c5356531
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <time.h>
  // <<< BUG ANCHOR
#include "btree_gist.h"
#include "btree_utils_num.h"
#include "common/int.h"
#include "utils/fmgrprotos.h"
#include "utils/rel.h"
#include "utils/sortsupport.h"
/* …（同文件无关代码省略）… */
static double
intr2num(const Interval *i)
{
	return INTERVAL_TO_SEC(i);
}

static float8
gbt_intv_dist(const void *a, const void *b, FmgrInfo *flinfo)
{
	return fabs(intr2num((const Interval *) a) - intr2num((const Interval *) b));
}

/*
/* …（同文件无关代码省略）… */
	}

	/*
	 * Do what interval_mi() would do, except report interval +Infinity rather
	 * than throwing an out-of-range error.
	 */
	if (pg_sub_s32_overflow(a->month, b->month, &result->month) ||
		pg_sub_s32_overflow(a->day, b->day, &result->day) ||
		pg_sub_s64_overflow(a->time, b->time, &result->time) ||
		INTERVAL_NOT_FINITE(result))
		INTERVAL_NOEND(result);

	PG_RETURN_INTERVAL_P(result);
}
/* …（同文件无关代码省略）… */
	inew[0] = intr2num(&newentry->lower);
	inew[1] = intr2num(&newentry->upper);

	penalty_num(result, iorg[0], iorg[1], inew[0], inew[1]);

	PG_RETURN_POINTER(result);
}
