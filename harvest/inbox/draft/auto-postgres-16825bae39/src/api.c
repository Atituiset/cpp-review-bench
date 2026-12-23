// AUTO-DRAFT from postgres/postgres PR #7eaddf0708e7dcf981f5d0a3f8403bb533890eef
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#include "snowball_runtime.h"

static const struct SN_env default_SN_env;

extern struct SN_env * SN_new_env(int alloc_size)
{
    struct SN_env * z = (struct SN_env *) malloc(alloc_size);
    if (z == NULL) return NULL;
    *z = default_SN_env;
    z->p = create_s();
    if (z->p == NULL) {
        SN_delete_env(z);
/* …（同文件无关代码省略）… */
    return z;
}

extern void SN_delete_env(struct SN_env * z)
{
    if (z == NULL) return;
