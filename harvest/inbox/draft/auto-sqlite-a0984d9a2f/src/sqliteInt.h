// AUTO-DRAFT from sqlite/sqlite PR #7e00283a9263866d1d6090a8a7bc265997d2bf3c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdint.h>

#  define INT16_TYPE int16_t
/* …（同文件无关代码省略）… */
#  define UINT8_TYPE uint8_t
/* …（同文件无关代码省略）… */
typedef UINT8_TYPE u8;             /* 1-byte unsigned integer */
/* …（同文件无关代码省略）… */
typedef INT16_TYPE LogEst;
/* …（同文件无关代码省略）… */
  int iCur;              /* Ephemeral table holding the materialization */
  LogEst nRowEst;        /* Estimated number of rows in the table */
  u8 eM10d;              /* The MATERIALIZED flag */
};

