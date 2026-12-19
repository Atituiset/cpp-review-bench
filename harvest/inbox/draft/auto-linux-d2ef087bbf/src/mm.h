// AUTO-DRAFT from torvalds/linux PR #bd9c4c05c9d179dd6cb75f90dcf74ff6c8e3986d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

	return test_bit(flag, ACCESS_PRIVATE(&mm->flags, __mm_flags));
}

static inline bool mm_flags_test_and_set(int flag, struct mm_struct *mm)
{
	return test_and_set_bit(flag, ACCESS_PRIVATE(&mm->flags, __mm_flags));
