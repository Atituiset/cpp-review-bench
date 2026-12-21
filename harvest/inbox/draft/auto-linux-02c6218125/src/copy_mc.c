// AUTO-DRAFT from torvalds/linux PR #fae3e463dac9926c64706e7be700bc83dddaa287
#define copy_mc_fragile_enabled (static_branch_unlikely(&copy_mc_fragile_key))
/* …（同文件无关代码省略）… */
{
	unsigned long ret;
  // <<< BUG ANCHOR
	if (copy_mc_fragile_enabled) {
		instrument_copy_to_user(dst, src, len);
		__uaccess_begin();
		ret = copy_mc_fragile((__force void *)dst, src, len);
		__uaccess_end();
		return ret;
	}

	if (cpu_feature_enabled(X86_FEATURE_ERMS)) {
		instrument_copy_to_user(dst, src, len);
		__uaccess_begin();
		ret = copy_mc_enhanced_fast_string((__force void *)dst, src, len);
		__uaccess_end();
		return ret;
	}

	return copy_user_generic((__force void *)dst, src, len);
}
