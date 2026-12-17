// AUTO-DRAFT from torvalds/linux PR #f44a4fe50d4b32a2724e239ebdfacb150f0159a3
	data->enable = enable;
	data->count = count;
	data->file = file;
  // <<< BUG ANCHOR
	ret = register_ftrace_function_probe(glob, tr, ops, data);
	/*
/* …（同文件无关代码省略）… */
	 */

	/* Just return zero, not the number of enabled functions */
	if (ret > 0)
		return 0;

	kfree(data);
