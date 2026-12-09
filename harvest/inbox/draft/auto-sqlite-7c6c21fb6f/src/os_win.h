// AUTO-DRAFT from sqlite/sqlite PR #1827d154ea49f5fe9dc920d668466047b7ed7b66
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>

/*
** Include the primary Windows SDK header file.
*/
#include "windows.h"

#ifdef __CYGWIN__
# include <sys/cygwin.h>
# include <sys/stat.h> /* amalgamator: dontcache */
# include <unistd.h> /* amalgamator: dontcache */
# include <errno.h> /* amalgamator: dontcache */
#endif

/*
