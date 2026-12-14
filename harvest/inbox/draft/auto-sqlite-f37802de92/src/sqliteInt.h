// AUTO-DRAFT from sqlite/sqlite PR #0fe0bc3d2534668aa2bc42ba197ca73362428700
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdlib.h>

** The number of different kinds of things that can be limited
** using the sqlite3_limit() interface.
*/
#define SQLITE_N_LIMIT (SQLITE_LIMIT_CTES+1)

/*
** Lookaside malloc is a set of fixed-size buffers that can be used
/* …（同文件无关代码省略）… */
  int nVdbeRead;                /* Number of active VDBEs that read or write */
  int nVdbeWrite;               /* Number of active VDBEs that read and write */
  int nVdbeExec;                /* Number of nested calls to VdbeExec() */
  int nVDestroy;                /* Number of active OP_VDestroy operations */
  int nExtension;               /* Number of loaded extensions */
  void **aExtension;            /* Array of shared library handles */
