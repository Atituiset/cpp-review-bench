// AUTO-DRAFT from postgres/postgres PR #a06f5636f627f58e7c41410b530a845017b3a59a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <string.h>

		local_node->boolop = OR_EXPR;
	else if (length == 3 && strncmp(token, "not", 3) == 0)
		local_node->boolop = NOT_EXPR;
	else
		elog(ERROR, "unrecognized boolop \"%.*s\"", length, token);
