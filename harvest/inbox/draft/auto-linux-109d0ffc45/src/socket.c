// AUTO-DRAFT from torvalds/linux PR #a81a4d7804b4379744ece09c62ace8efb44840bc
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR

struct socket *sock_from_file(struct file *file)
{
	if (likely(file->f_op == &socket_file_ops))
		return file->private_data;	/* set in sock_alloc_file */

	return NULL;
}
EXPORT_SYMBOL(sock_from_file);
