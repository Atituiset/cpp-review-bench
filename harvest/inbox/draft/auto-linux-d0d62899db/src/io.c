// AUTO-DRAFT from torvalds/linux PR #d0d767939b4e8d581e6f4947b8b223282b99b8b1
	uoff_t new_size;
	uoff_t data_to = object->object_size;
	uoff_t end = start + len;
	int ret;
  // <<< BUG ANCHOR
	if (!file)
/* …（同文件无关代码省略）… */
clear_gap:
	/* We need to clear any partial padding that got jumped over.  It
	 * *should* be all zeros, but shared-writable mmap exists...
	 */
	if (old_size > data_to) {
		trace_cachefiles_trunc(object, inode, data_to, old_size,
				       cachefiles_trunc_clear_padding);
		ret = cachefiles_inject_write_error();
		if (ret == 0)
			ret = vfs_fallocate(file, FALLOC_FL_ZERO_RANGE,
					    data_to, old_size - data_to);
		if (ret < 0) {
			trace_cachefiles_io_error(object, inode, ret,
						  cachefiles_trace_fallocate_error);
