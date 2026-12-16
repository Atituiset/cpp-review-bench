// AUTO-DRAFT from postgres/postgres PR #e619d88032b60d2c915c5106ea06efb780f98425
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

	if (!cstate->routine->CopyFromOneRow(cstate, econtext, values, nulls))
		return false;

	/*
	 * Now compute and insert any defaults available for the columns not
	 * provided by the input data.  Anything not processed here or above will
