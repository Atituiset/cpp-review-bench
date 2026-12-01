// AUTO-DRAFT from postgres/postgres PR #026b3b282a4a18801d22b85509dbf6868f48168e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>

cleanup_output_dirs(void)
{
	fclose(log_opts.internal);

	/* Remove dump and log files? */
	if (log_opts.retain)
