// AUTO-DRAFT from torvalds/linux PR #13de73abd1005327054d7f574099a7af6e52f7e6
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
struct fan_fsid {
	struct super_block *sb;
	__kernel_fsid_t id;
	bool weak;
};
/* …（同文件无关代码省略）… */
{
	struct inode *inode = NULL;
	struct fsnotify_group *group;
	struct path path;
	struct fan_fsid __fsid, *fsid = NULL;
	struct user_namespace *user_ns = NULL;
/* …（同文件无关代码省略）… */
		return -EBADF;

	/* verify that this is indeed an fanotify instance */
	if (unlikely(fd_file(f)->f_op != &fanotify_fops))
		return -EINVAL;
	group = fd_file(f)->private_data;

	/* Only report mount events on mnt namespace */
	if (FAN_GROUP_FLAG(group, FAN_REPORT_MNT)) {
