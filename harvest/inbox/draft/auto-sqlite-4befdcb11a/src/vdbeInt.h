// AUTO-DRAFT from sqlite/sqlite PR #c6a90bf0f2461fd27c99019fea98058e3798f2b3
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#define MEM_Zero      0x0400   /* Mem.i contains count of 0s appended to blob */
/* …（同文件无关代码省略）… */
#define MEM_TypeMask  0x0dbf   /* Mask of type bits */
/* …（同文件无关代码省略）… */
#define MEM_Dyn       0x1000   /* Need to call Mem.xDel() on Mem.z */
/* …（同文件无关代码省略）… */
#define MEM_Agg       0x8000   /* Mem.z points to an agg function context */
/* …（同文件无关代码省略）… */
  (((X)->flags&(MEM_Agg|MEM_Dyn))!=0)

/*
** Clear any existing type flags from a Mem and replace them with f
*/
#define MemSetTypeFlag(p, f) \
   ((p)->flags = ((p)->flags&~(MEM_TypeMask|MEM_Zero))|f)

/*
** True if Mem X is a NULL-nochng type.
