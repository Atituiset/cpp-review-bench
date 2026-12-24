// AUTO-DRAFT from sqlite/sqlite PR #8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>

**
** A minimal <stdio.h> for the non-Emscripten WASM build, implemented
** by wasm-stdio.c.  The library uses these only when built with
** SQLITE_DEBUG.  Test programs such as speedtest1 also use them.
*/
#ifndef WASM_LIBC_STDIO_H
#define WASM_LIBC_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct FILE FILE;
extern FILE *stderr;
extern FILE *stdout;
int fprintf(FILE*, const char*, ...);
/* …（同文件无关代码省略）… */
int putchar(int);
FILE *fopen(const char*, const char*);
int fclose(FILE*);
#endif /* WASM_LIBC_STDIO_H */
