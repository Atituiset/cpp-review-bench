// AUTO-DRAFT from sqlite/sqlite PR #80108e713fca5e0bd07368dec3c48c0ad10fe6ca
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

#include "sqliteInt.h"
#include <stdlib.h>
#include <assert.h>
#ifndef SQLITE_OMIT_FLOATING_POINT
#include <math.h>
#endif
#include "vdbeInt.h"

/*
