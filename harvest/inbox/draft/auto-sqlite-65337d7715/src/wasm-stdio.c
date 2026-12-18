// AUTO-DRAFT from sqlite/sqlite PR #b9aa7cd007d1f14f3fd398f0ca4ac33522e27caa
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "sqlite3.h"

#define WASM_IMPORT(NAME) \
  __attribute__((import_module("env"), import_name(#NAME)))
/* …（同文件无关代码省略）… */
  return fputc(c, stdout);
}

int vfprintf(FILE *pFile, const char *zFmt, va_list ap){
  char *z = sqlite3_vmprintf(zFmt, ap);
  int n;
