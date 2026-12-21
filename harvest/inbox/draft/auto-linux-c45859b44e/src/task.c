// AUTO-DRAFT from torvalds/linux PR #2381637bf402cfff78b46dd7c6d01ef6dd4dfb26
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
 */

#include <linux/gfp.h>
#include <linux/ptrace.h>
#include <linux/task_work.h>

/* …（同文件无关代码省略）… */

static const char *get_current_exe_path(char *buffer, int buffer_size)
{
	struct file *exe_file;
	struct path p;
	const char *path_str;

	exe_file = get_task_exe_file(current);
	if (!exe_file)
		return ERR_PTR(-ENOENT);
	p = exe_file->f_path;
	path_get(&p);

	if (aa_path_name(&p, FLAG_VIEW_SUBNS, buffer, &path_str, NULL, NULL))
		path_str = ERR_PTR(-ENOMEM);

	fput(exe_file);
	path_put(&p);

	return path_str;
}
