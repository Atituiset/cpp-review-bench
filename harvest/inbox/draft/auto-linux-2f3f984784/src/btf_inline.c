// AUTO-DRAFT from torvalds/linux PR #db76e4b3b62c3466ba829ce49da26324be6ae1f2
#include <bpf/libbpf.h>

#define BTF_SYSFS_DIR		"/sys/kernel/btf"
#define BTF_INLINE_SUFFIX	".inline"

/*
 * For a specific inline site, verify we have the right function,
