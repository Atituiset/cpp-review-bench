// AUTO-DRAFT from sqlite/sqlite PR #e566a80857c38ae213f9fe7474bc5a5574d1627a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stdint.h>
  // <<< BUG ANCHOR
************************************************************************
**
** This is the auto-generated "amalgamation build" of libpitch's
** libpitch.c. It was amalgamated using:
**
** ./pitch -I/home/stephan/f/pitch -DembedHeader ./tool/libpitch.pitch.c
**
** with libpitch 0.1.0 (2026-12-26 16:38:27.328 UTC)
*/
#if !defined(_POSIX_C_SOURCE)
#  define _POSIX_C_SOURCE 200809L /* for fdopen() in stdio.h */
/* …（同文件无关代码省略）… */
#if !defined(NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED)
#define NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED
#define PITCH_PACKAGE_NAME "libpitch"
#define PITCH_LIB_VERSION "0.1.0"
#define PITCH_LIB_VERSION_HASH "9756e8cc78ed7f308bcf352dc4585d109d75a30597ed34078167f8497490a01c"
#define PITCH_LIB_VERSION_TIMESTAMP "2026-12-26 16:38:27.328 UTC"
#define PITCH_LIB_CONFIG_TIMESTAMP "2026-12-26 16:41 GMT"
/*
** Construct PITCH_VERSION as a single string, instead of macro
** concatenation, so that libpitch's own amalgamation build can do:
** ##include -delimiter '#' "VERSION.h"
*/
#define PITCH_VERSION "0.1.0 9756e8cc78ed7f308bcf352dc4585d109d75a30597ed34078167f8497490a01c @ 2026-12-26 16:38:27.328 UTC"
#define PITCH_PLATFORM_EXT_DLL ".so"
#define PITCH_MODULE_PATH ".:/usr/local/lib/pitch"
/*
/* …（同文件无关代码省略）… */
************************************************************************
**
** This is the auto-generated "amalgamation build" of libpitch's
** libpitch.h. It was amalgamated using:
**
** ./pitch -I/home/stephan/f/pitch ./tool/libpitch.pitch.h
**
** with libpitch 0.1.0 (2026-12-26 16:38:27.328 UTC)
*/
#define PITCH_AMALGAMATION
/* begin file: src/pitch.h */
/* …（同文件无关代码省略）… */
#  define PITCH_EXPORT extern
/* …（同文件无关代码省略）… */
typedef struct pitch pitch;
/* …（同文件无关代码省略）… */
*/
PITCH_EXPORT bool pitch_rc_is_script(int rc);

/**
   Returns a string containing library version information in an
   unspecified format. The returned bytes are static.
*/
PITCH_EXPORT char const * pitch_version(void);

/**
   PITCH_BITNESS specifies whether the library should use 32- or 64-bit
   integer types for its size/length measurements. It's difficult to
/* …（同文件无关代码省略）… */
typedef int32_t pitch_strlen_t;
/* …（同文件无关代码省略）… */
#  define PITCH_PLATFORM_IS_WASM 0
#endif

/**
   Generic interface for streaming in data. Implementations must read
   (at most) *n bytes from their input, copy it to dest, assign *n to
/* …（同文件无关代码省略）… */
typedef struct pitch_ctor_opt pitch_ctor_opt;
/* …（同文件无关代码省略）… */

/**
   The current pitch_api_thunk::apiVersion value.  See
   pitch_api_thunk_map. Format: YYYYMMDDx where x is initially 0, but
   sometimes LLM assistance gets us multiple version bumps in a single
   day.
*/
#define pitch_api_thunk_version 202611290 /* YYYYMMDDx (see docs above) */

/**
   This stub object is provided for pitch interface compatibility with
/* …（同文件无关代码省略）… */
  return PITCH_VERSION;
}

PITCH__EXPORT(int,pitch_ctor)(pitch **p, pitch_ctor_opt const * opt){
  static const pitch_ctor_opt dfltOpt = {0};
  static const pitch empty = {
/* …（同文件无关代码省略）… */
    rc = pitch_var_set(pp, "::argv", 6, (char*)b->mem,
                      (pitch_strlen_t)b->used);
  }
#if defined(PITCH_MAIN_INIT)
  /**
     Define PITCH_MAIN_INIT to the name of a function with the
