// AUTO-DRAFT from postgres/postgres PR #929b6673b8d3c34da8935881a67776b5bad7a634
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>

 * prompt: the prompt string to be used
 * query_buf: buffer containing lines already read in the current command
 * (query_buf is not modified here, but may be consulted for tab completion)
 *
 * prompt_ctx can optionally be provided to allow the wait to be canceled by
 * SIGINT, like in pg_get_line_append().  If canceled, the result is NULL and
/* …（同文件无关代码省略）… */
 */
char *
gets_interactive(const char *prompt, PQExpBuffer query_buf,
				 PromptInterruptContext *prompt_ctx)
{
#ifdef USE_READLINE
/* …（同文件无关代码省略）… */
		rl_reset_screen_size();
#endif

		/* Make current query_buf available to tab completion callback */
		tab_completion_query_buf = query_buf;
