// AUTO-DRAFT from sqlite/sqlite PR #66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdint.h>
  // <<< BUG ANCHOR
#  define INT16_TYPE int16_t
/* …（同文件无关代码省略）… */
typedef INT16_TYPE i16;            /* 2-byte signed integer */
/* …（同文件无关代码省略）… */
typedef struct Column Column;
/* …（同文件无关代码省略）… */
typedef struct Parse Parse;
/* …（同文件无关代码省略）… */
typedef struct Table Table;
/* …（同文件无关代码省略）… */
typedef struct Token Token;
/* …（同文件无关代码省略）… */
# define sqlite3TableColumnToStorage(T,X) (X)  /* No-op pass-through */
# define sqlite3StorageColumnToTable(T,X) (X)  /* No-op pass-through */
/* …（同文件无关代码省略）… */
  i16 sqlite3TableColumnToStorage(Table*, i16);
  i16 sqlite3StorageColumnToTable(Table*, i16);
#endif
void sqlite3StartTable(Parse*,Token*,Token*,int,int,int,int);
#if SQLITE_ENABLE_HIDDEN_COLUMNS
  void sqlite3ColumnPropertiesFromName(Table*, Column*);
#else
# define sqlite3ColumnPropertiesFromName(T,C) /* no-op */
