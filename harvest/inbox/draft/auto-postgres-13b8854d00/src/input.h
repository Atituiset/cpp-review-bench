// AUTO-DRAFT from postgres/postgres PR #cdb9c0540f05c4b57f6faa0df1faff8877913384
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
  // <<< BUG ANCHOR
#endif							/* HAVE_READLINE_READLINE_H, etc */
#endif							/* HAVE_LIBREADLINE */

#include "pqexpbuffer.h"


extern char *gets_interactive(const char *prompt, PQExpBuffer query_buf);
extern char *gets_fromFile(FILE *source);

extern void initializeInput(int flags);
