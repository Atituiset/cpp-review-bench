// AUTO-DRAFT from postgres/postgres PR #2e66cb5bdfe61c3950a9b526c4157539c5356531
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <time.h>

 * Convert an Interval to an approximate equivalent number of seconds
 * (as a double).  Here because we need it for time/timetz as well as
 * interval.  See interval_cmp_internal for comparison.
 */
#define INTERVAL_TO_SEC(ivp) \
	(((double) (ivp)->time) / ((double) USECS_PER_SEC) + \
