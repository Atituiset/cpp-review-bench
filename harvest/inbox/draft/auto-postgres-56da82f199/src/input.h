// AUTO-DRAFT from postgres/postgres PR #929b6673b8d3c34da8935881a67776b5bad7a634
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>


#include "common/string.h"
#include "pqexpbuffer.h"


extern char *gets_interactive(const char *prompt, PQExpBuffer query_buf,
							  PromptInterruptContext *prompt_ctx);
extern char *gets_fromFile(FILE *source, PromptInterruptContext *prompt_ctx);
