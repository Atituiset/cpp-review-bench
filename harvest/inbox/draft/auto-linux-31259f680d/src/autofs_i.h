// AUTO-DRAFT from torvalds/linux PR #d0d767939b4e8d581e6f4947b8b223282b99b8b1
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/list.h>
#include <linux/completion.h>
#include <linux/file.h>
#include <linux/magic.h>
#include <linux/fs_context.h>
/* …（同文件无关代码省略）… */
	struct dentry	*dentry;
	int		flags;
  // <<< BUG ANCHOR
	struct completion expire_complete;

	struct list_head active;
