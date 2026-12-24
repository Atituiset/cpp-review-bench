// AUTO-DRAFT from sqlite/sqlite PR #8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <string.h>

size_t strspn(const char*, const char*);
size_t strcspn(const char*, const char*);
char *strstr(const char*, const char*);
#endif /* WASM_LIBC_STRING_H */
