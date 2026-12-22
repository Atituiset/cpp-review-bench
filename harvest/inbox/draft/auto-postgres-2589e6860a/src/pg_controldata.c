// AUTO-DRAFT from postgres/postgres PR #a55b908ff946cdd3ce32c0ba8e82288af1a89b0d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
	char		pgctime_str[128];
	char		ckpttime_str[128];
	char		mock_auth_nonce_str[MOCK_AUTH_NONCE_LEN * 2 + 1];
	const char *strftime_fmt = "%c";
	const char *progname;
	char		xlogfilename[MAXFNAMELEN];
	int			c;
/* …（同文件无关代码省略）… */
	 * timestamps are within the range of time_t; that should be the case in
	 * all foreseeable circumstances, so we don't bother importing the
	 * backend's timezone library into pg_controldata.
	 *
	 * Use variable for format to suppress overly-anal-retentive gcc warning
	 * about %c
	 */
	time_tmp = (time_t) ControlFile->time;
	tm_tmp = localtime(&time_tmp);

	if (tm_tmp != NULL)
		strftime(pgctime_str, sizeof(pgctime_str), strftime_fmt, tm_tmp);
	else
		snprintf(pgctime_str, sizeof(pgctime_str), _("???"));

	time_tmp = (time_t) ControlFile->checkPointCopy.time;
	tm_tmp = localtime(&time_tmp);

	if (tm_tmp != NULL)
		strftime(ckpttime_str, sizeof(ckpttime_str), strftime_fmt, tm_tmp);
	else
		snprintf(ckpttime_str, sizeof(ckpttime_str), _("???"));
