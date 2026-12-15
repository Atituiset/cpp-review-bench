// AUTO-DRAFT from torvalds/linux PR #9e74372f2d5d53703018ea93805f0f3315399193
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <errno.h>
  // <<< BUG ANCHOR
	 * @filp: a readonly file descriptor for the file
	 *
	 * The filesystem must do any needed filesystem-specific preparations
	 * for enabling verity, e.g. evicting inline data.  It also must return
	 * -EBUSY if verity is already being enabled on the given file.
	 *
	 * i_rwsem is held for write.
	 *
/* …（同文件无关代码省略）… */
	 * the on-disk inode.  Finally, on success (only when rollback is no
	 * longer possible!) it must set S_VERITY in the VFS inode.
	 *
	 * i_rwsem is held for write, but it may have been dropped between
	 * ->begin_enable_verity() and ->end_enable_verity().
	 *
	 * Return: 0 on success, -errno on failure
	 */
/* …（同文件无关代码省略）… */
	 * @digest_size: size of zero_digest, in bytes
	 *
	 * This is only called between ->begin_enable_verity() and
	 * ->end_enable_verity().
	 *
	 * Return: 0 on success, -errno on failure
	 */
