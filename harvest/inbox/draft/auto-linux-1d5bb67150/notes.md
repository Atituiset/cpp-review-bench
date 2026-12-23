# auto-linux-1d5bb67150

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#453cf5ed1430f5943f319719d9e0136dddd0f75a](https://github.com/torvalds/linux/commit/453cf5ed1430f5943f319719d9e0136dddd0f75a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 181 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #453cf5ed1430f5943f319719d9e0136dddd0f75a (https://github.com/torvalds/linux/commit/453cf5ed1430f5943f319719d9e0136dddd0f75a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2532；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 453cf5ed1430f5943f319719d9e0136dddd0f75a Merge tag 'mm-nonmm-stable-2026-12-20-23-57' of git://git.kernel.org/pub/scm/linux/kernel/git/akpm/mm :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -9,6 +9,7 @@
 
 #include <linux/capability.h>
 #include <linux/fs.h>
+#include <linux/iomap.h>
 #include <linux/types.h>
 #include <linux/slab.h>
 #include <linux/highmem.h>
@@ -47,6 +48,7 @@
 #include "quota.h"
 #include "refcounttree.h"
 #include "ocfs2_trace.h"
+#include "namei.h"
 
 #include "buffer_head_io.h"
 
@@ -134,6 +136,13 @@ static int ocfs2_file_open(struct inode *inode, struct file *file)
 
 	file->f_mode |= FMODE_NOWAIT;
 
+	/*
+	 * Direct I/O is served through iomap_dio_rw() from
+	 * ocfs2_file_{read,write}_iter() rather than an a_ops->direct_IO
+	 * method, so advertise O_DIRECT capability explicitly here.
+	 */
+	file->f_mode |= FMODE_CAN_ODIRECT;
+
 leave:
 	return status;
 }
@@ -1194,9 +1203,9 @@ int ocfs2_setattr(const struct mnt_idmap *idmap, struct dentry *dentry,
 	size_change = S_ISREG(inode->i_mode) && attr->ia_valid & ATTR_SIZE;
 	if (size_change) {
 		/*
-		 * Here we should wait dio to finish before inode lock
-		 * to avoid a deadlock between ocfs2_setattr() and
-		 * ocfs2_dio_end_io_write()
+		 * Here we should wait for in-flight direct I/O to finish
+		 * before taking the inode lock, to avoid a deadlock between
+		 * ocfs2_setattr() and direct I/O completion.
 		 */
 		inode_dio_wait(inode);
 
@@ -1969,7 +1978,7 @@ int ocfs2_remove_inode_range(struct inode *inode,
  */
 static int __ocfs2_change_file_space(struct file *file, struct inode *inode,
 				     loff_t f_pos, unsigned int cmd,
-				     struct ocfs2_space_resv *sr,
+				     struct space_resv *sr,
 				     int change_size)
 {
 	int ret;
@@ -2033,8 +2042,8 @@ static int __ocfs2_change_file_space(struct file *file, struct inode *inode,
 	}
 	size = sr->l_start + sr->l_len;
 
-	if (cmd == OCFS2_IOC_RESVSP || cmd == OCFS2_IOC_RESVSP64 ||
-	    cmd == OCFS2_IOC_UNRESVSP || cmd == OCFS2_IOC_UNRESVSP64) {
+	if (cmd == FS_IOC_RESVSP || cmd == FS_IOC_RESVSP64 ||
+	    cmd == FS_IOC_UNRESVSP || cmd == FS_IOC_UNRESVSP64) {
 		if (sr->l_len <= 0) {
 			ret = -EINVAL;
 			goto out_inode_unlock;
@@ -2051,17 +2060,17 @@ static int __ocfs2_change_file_space(struct file *file, struct inode *inode,
 
 	down_write(&OCFS2_I(inode)->ip_alloc_sem);
 	switch (cmd) {
-	case OCFS2_IOC_RESVSP:
-	case OCFS2_IOC_RESVSP64:
+	case FS_IOC_RESVSP:
+	case FS_IOC_RESVSP64:
 		/*
 		 * This takes unsigned offsets, but the signed ones we
 		 * pass have been checked against overflow above.
 		 */
 		ret = ocfs2_allocate_unwritten_extents(inode, sr->l_start,
 						       sr->l_len);
 		break;
-	case OCFS2_IOC_UNRESVSP:
-	case OCFS2_IOC_UNRESVSP64:
+	case FS_IOC_UNRESVSP:
+	case FS_IOC_UNRESVSP64:
 		ret = ocfs2_remove_inode_range(inode, di_bh, sr->l_start,
 					       sr->l_len);
 		break;
@@ -2115,16 +2124,16 @@ static int __ocfs2_change_file_space(struct file *file, struct inode *inode,
 }
 
 int ocfs2_change_file_space(struct file *file, unsigned int cmd,
-			    struct ocfs2_space_resv *sr)
+			    struct space_resv *sr)
 {
 	struct inode *inode = file_inode(file);
 	struct ocfs2_super *osb = OCFS2_SB(inode->i_sb);
 	int ret;
 
-	if ((cmd == OCFS2_IOC_RESVSP || cmd == OCFS2_IOC_RESVSP64) &&
+	if ((cmd == FS_IOC_RESVSP || cmd == FS_IOC_RESVSP64) &&
 	    !ocfs2_writes_unwritten_extents(osb))
 		return -ENOTTY;
-	else if ((cmd == OCFS2_IOC_UNRESVSP || cmd == OCFS2_IOC_UNRESVSP64) &&
+	else if ((cmd == FS_IOC_UNRESVSP || cmd == FS_IOC_UNRESVSP64) &&
 		 !ocfs2_sparse_alloc(osb))
 		return -ENOTTY;
 
@@ -2147,9 +2156,9 @@ static long ocfs2_fallocate(struct file *file, int mode, loff_t offset,
 {
 	struct inode *inode = file_inode(file);
 	struct ocfs2_super *osb = OCFS2_SB(inode->i_sb);
-	struct ocfs2_space_resv sr;
+	struct space_resv sr;
 	int change_size = 1;
-	int cmd = OCFS2_IOC_RESVSP64;
+	int cmd = FS_IOC_RESVSP64;
 	int ret = 0;
 
 	if (mode & ~(FALLOC_FL_KEEP_SIZE | FALLOC_FL_PUNCH_HOLE))
@@ -2166,7 +2175,7 @@ static long ocfs2_fallocate(struct file *file, int mode, loff_t offset,
 	}
 
 	if (mode & FALLOC_FL_PUNCH_HOLE)
-		cmd = OCFS2_IOC_UNRESVSP64;
+	
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__generic_file_write_iter`
- 外部函数：`brelse`
- 外部函数：`cpu_to_le16`
- 外部函数：`d_inode`
- 外部函数：`down_read`
- 外部函数：`down_read_trylock`
- 外部函数：`down_write`
- 外部函数：`down_write_trylock`
- 外部函数：`dquot_alloc_space_nodirty`
- 外部函数：`dquot_free_space`
- 外部函数：`file_inode`
- 外部函数：`filemap_fdatawrite_range`
- 外部函数：`generic_file_read_iter`
- 外部函数：`i_size_read`
- 外部函数：`inode_dio_wait`
- 外部函数：`inode_lock`
- 外部函数：`inode_unlock`
- 外部函数：`is_sync_kiocb`
- 外部函数：`le16_to_cpu`
- 外部函数：`le32_to_cpu`
- 外部函数：`le64_to_cpu`
- 外部函数：`mlog_errno`
- 外部函数：`ocfs2_add_clusters_in_btree`
- 外部函数：`ocfs2_align_bytes_to_clusters`
- 外部函数：`ocfs2_allocate_extend_trans`
- 外部函数：`ocfs2_blocks_for_bytes`
- 外部函数：`ocfs2_blocks_to_clusters`
- 外部函数：`ocfs2_bytes_to_clusters`
- 外部函数：`ocfs2_calc_extend_credits`
- 外部函数：`ocfs2_clusters_for_bytes`
- 外部函数：`ocfs2_clusters_to_blocks`
- 外部函数：`ocfs2_clusters_to_bytes`
- 外部函数：`ocfs2_commit_trans`
- 外部函数：`ocfs2_convert_inline_data_to_extents`
- 外部函数：`ocfs2_dio_end_io_write`
- 外部函数：`ocfs2_find_cpos_for_left_leaf`
- 外部函数：`ocfs2_find_path`
- 外部函数：`ocfs2_free_alloc_context`
- 外部函数：`ocfs2_free_path`
- 外部函数：`ocfs2_get_clusters`
- 外部函数：`ocfs2_init_dealloc_ctxt`
- 外部函数：`ocfs2_init_dinode_extent_tree`
- 外部函数：`ocfs2_inode_lock`
- 外部函数：`ocfs2_inode_unlock`
- 外部函数：`ocfs2_iocb_init_rw_locked`
- 外部函数：`ocfs2_iocb_is_rw_locked`
- 外部函数：`ocfs2_iocb_set_rw_locked`
- 外部函数：`ocfs2_is_refcount_inode`
- 外部函数：`ocfs2_journal_access_di`
- 外部函数：`ocfs2_journal_dirty`
- 外部函数：`ocfs2_lock_allocators`
- 外部函数：`ocfs2_max_inline_data_with_xattr`
- 外部函数：`ocfs2_new_path_from_et`
- 外部函数：`ocfs2_overwrite_io`
- 外部函数：`ocfs2_read_inode_block`
- 外部函数：`ocfs2_rec_clusters`
- 外部函数：`ocfs2_refcount_cow`
- 外部函数：`ocfs2_refcount_tree`
- 外部函数：`ocfs2_reinit_path`
- 外部函数：`ocfs2_remove_btree_range`
- 外部函数：`ocfs2_run_deallocs`
- 外部函数：`ocfs2_rw_unlock`
- 外部函数：`ocfs2_schedule_truncate_log_flush`
- 外部函数：`ocfs2_setattr`
- 外部函数：`ocfs2_size_fits_inline_data`
- 外部函数：`ocfs2_sparse_alloc`
- 外部函数：`ocfs2_start_trans`
- 外部函数：`ocfs2_truncate_inline`
- 外部函数：`ocfs2_try_inode_lock`
- 外部函数：`ocfs2_try_rw_lock`
- 外部函数：`ocfs2_update_inode_fsync_trans`
- 外部函数：`ocfs2_writes_unwritten_extents`
- 外部函数：`path_leaf_el`
- 外部函数：`read_folio`
- 外部函数：`sb_issue_zeroout`
- 外部函数：`setattr_should_drop_suidgid`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`trace_generic_file_read_iter_ret`
- 外部函数：`trace_ocfs2_extend_allocation`
- 外部函数：`trace_ocfs2_extend_allocation_end`
- 外部函数：`trace_ocfs2_file_write_iter_enabled`
- 外部函数：`trace_ocfs2_prepare_inode_for_write`
- 外部函数：`trace_ocfs2_remove_inode_range`
- 外部函数：`trace_ocfs2_write_remove_suid`
- 外部函数：`trace_ocfs2_zero_partial_clusters`
- 外部函数：`trace_ocfs2_zero_partial_clusters_range1`
- 外部函数：`trace_ocfs2_zero_partial_clusters_range2`
- 外部函数：`truncate_inode_pages`
- 外部函数：`truncate_inode_pages_range`
- 外部函数：`unlikely`
- 外部函数：`unmap_mapping_range`
- 外部函数：`up_read`
- 外部函数：`up_write`
- 外部函数：`writes`
- 外部函数：`xchg`
- 大写宏：`ATTR_SIZE`
- 大写宏：`BUG_ON`
- 大写宏：`EAGAIN`
- 大写宏：`EINVAL`
- 大写宏：`EIOCBQUEUED`
- 大写宏：`ENOMEM`
- 大写宏：`ENOSPC`
- 大写宏：`ENOTTY`
- 大写宏：`EOF`
- 大写宏：`EOPNOTSUPP`
- 大写宏：`FALLOC_FL_KEEP_SIZE`
- 大写宏：`FALLOC_FL_PUNCH_HOLE`
- 大写宏：`FMODE_NOWAIT`
- 大写宏：`GFP_NOFS`
- 大写宏：`INODE_CACHE`
- 大写宏：`IOCB_DIRECT`
- 大写宏：`IOCB_NOWAIT`
- 大写宏：`IS_ERR`
- 大写宏：`IS_SYNC`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`OCFS2_EXT_REFCOUNTED`
- 大写宏：`OCFS2_I`
- 大写宏：`OCFS2_INLINE_DATA_FL`
- 大写宏：`OCFS2_INODE_UPDATE_CREDITS`
- 大写宏：`OCFS2_IOC_RESVSP`
- 大写宏：`OCFS2_IOC_RESVSP64`
- 大写宏：`OCFS2_IOC_UNRESVSP`
- 大写宏：`OCFS2_IOC_UNRESVSP64`
- 大写宏：`OCFS2_JOURNAL_ACCESS_WRITE`
- 大写宏：`OCFS2_MOUNT_COHERENCY_BUFFERED`
- 大写宏：`OCFS2_SB`
- 大写宏：`O_DIRECT`
- 大写宏：`O_DSYNC`
- 大写宏：`PTR_ERR`
- 大写宏：`RESTART_META`
- 大写宏：`RESTART_NONE`
- 大写宏：`RESTART_TRANS`
- 大写宏：`S_ISGID`
- 大写宏：`S_ISREG`
- 大写宏：`S_ISUID`
- 大写宏：`S_IXGRP`
- 大写宏：`UINT_MAX`
- 外部类型：`COWed`
- 外部类型：`Check`
- 外部类型：`Clear`
- 外部类型：`CoW`
- 外部类型：`Concurrent`
- 外部类型：`For`
- 外部类型：`Here`
- 外部类型：`Hole`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`Need`
- 外部类型：`No`
- 外部类型：`Nothing`
- 外部类型：`Rather`
- 外部类型：`Release`
- 外部类型：`Since`
- 外部类型：`Skip`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Unfortunately`
- 外部类型：`Unwritten`
- 外部类型：`We`
- 外部类型：`address_space`
- 外部类型：`buffer_head`
- 外部类型：`dentry`
- 外部类型：`file`
- 外部类型：`handle_t`
- 外部类型：`inode`
- 外部类型：`iov_iter`
- 外部类型：`kiocb`
- 外部类型：`loff_t`
- 外部类型：`ocfs2_alloc_context`
- 外部类型：`ocfs2_alloc_restarted`
- 外部类型：`ocfs2_cached_dealloc_ctxt`
- 外部类型：`ocfs2_dinode`
- 外部类型：`ocfs2_extent_list`
- 外部类型：`ocfs2_extent_rec`
- 外部类型：`ocfs2_extent_tree`
- 外部类型：`ocfs2_path`
- 外部类型：`ocfs2_space_resv`
- 外部类型：`ocfs2_super`
- 外部类型：`size_t`
- 外部类型：`ssize_t`
- 外部类型：`super_block`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-1d5bb67150` → 本草稿移入 `cases/defect/auto-linux-1d5bb67150/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
