# auto-linux-d566406eb8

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
| 外部依赖数（dep_count） | 227 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #453cf5ed1430f5943f319719d9e0136dddd0f75a (https://github.com/torvalds/linux/commit/453cf5ed1430f5943f319719d9e0136dddd0f75a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1164；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 453cf5ed1430f5943f319719d9e0136dddd0f75a Merge tag 'mm-nonmm-stable-2026-12-20-23-57' of git://git.kernel.org/pub/scm/linux/kernel/git/akpm/mm :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4,6 +4,7 @@
  */
 
 #include <linux/fs.h>
+#include <linux/iomap.h>
 #include <linux/slab.h>
 #include <linux/highmem.h>
 #include <linux/pagemap.h>
@@ -113,19 +114,97 @@ static int ocfs2_symlink_get_block(struct inode *inode, sector_t iblock,
 	return err;
 }
 
-static int ocfs2_lock_get_block(struct inode *inode, sector_t iblock,
-		    struct buffer_head *bh_result, int create)
+static int ocfs2_lock_map_blocks(struct inode *inode,
+				 struct ocfs2_map_block *map, int flags,
+				 bool nowait)
 {
 	int ret = 0;
 	struct ocfs2_inode_info *oi = OCFS2_I(inode);
 
-	down_read(&oi->ip_alloc_sem);
-	ret = ocfs2_get_block(inode, iblock, bh_result, create);
+	if (nowait) {
+		if (!down_read_trylock(&oi->ip_alloc_sem))
+			return -EAGAIN;
+	} else {
+		down_read(&oi->ip_alloc_sem);
+	}
+	ret = ocfs2_map_blocks(inode, map, flags);
 	up_read(&oi->ip_alloc_sem);
 
 	return ret;
 }
 
+/* ocfs2 never allocates in this function */
+int ocfs2_map_blocks(struct inode *inode, struct ocfs2_map_block *map,
+		    int flags)
+{
+	int err = 0;
+	unsigned int ext_flags;
+	u64 max_blocks = map->len;
+	u64 p_blkno, count, past_eof;
+	struct ocfs2_super *osb = OCFS2_SB(inode->i_sb);
+	int create = flags & OCFS2_GET_BLOCKS_CREATE;
+
+	if (OCFS2_I(inode)->ip_flags & OCFS2_INODE_SYSTEM_FILE)
+		mlog(ML_NOTICE, "map_block on system inode 0x%p (%llu)\n",
+		     inode, inode->i_ino);
+
+	err = ocfs2_extent_map_get_blocks(inode, map->lblk, &p_blkno, &count,
+					  &ext_flags);
+	if (err) {
+		mlog(ML_ERROR, "get_blocks() failed, inode: 0x%p, "
+		     "block: %llu\n", inode, map->lblk);
+		goto bail;
+	}
+
+	if (max_blocks < count)
+		count = max_blocks;
+
+	map->pblk = p_blkno;
+	map->len = count;
+
+	/*
+	 * A truncate raced us and removed the cluster on a sparse file
+	 * system.  Bail with the flags clear: the read caller reports
+	 * IOMAP_HOLE, while the create caller (the direct-write re-write
+	 * probe) instead allocates the cluster, so a write is never handed
+	 * IOMAP_HOLE, which iomap_dio_iter() rejects.
+	 */
+	if (create && map->pblk == 0 && ocfs2_sparse_alloc(osb))
+		goto bail;
+
+	if (p_blkno) {
+		if (ext_flags & OCFS2_EXT_UNWRITTEN)
+			map->flags |= OCFS2_MAP_UNWRITTEN;
+		else
+			map->flags |= OCFS2_MAP_MAPPED;
+	}
+
+	past_eof = ocfs2_blocks_for_bytes(inode->i_sb, i_size_read(inode));
+
+	if (!ocfs2_sparse_alloc(osb)) {
+		/* detected a hole (unallocated extent) in a file */
+		if (map->pblk == 0 && map->lblk < past_eof) {
+			err = -EIO;
+			mlog(ML_ERROR,
+			     "iblock = %llu p_blkno = %llu blkno=(%llu)\n",
+			     (unsigned long long)map->lblk,
+			     (unsigned long long)map->pblk,
+			     (unsigned long long)OCFS2_I(inode)->ip_blkno);
+			mlog(ML_ERROR, "Size %llu, clusters %u\n",
+			     (unsigned long long)i_size_read(inode),
+			     OCFS2_I(inode)->ip_clusters);
+			dump_stack();
+			goto bail;
+		}
+	}
+
+	if (create && (map->lblk >= past_eof))
+		map->flags |= OCFS2_MAP_NEW;
+
+bail:
+	return err;
+}
+
 int ocfs2_get_block(struct inode *inode, sector_t iblock,
 		    struct buffer_head *bh_result, int create)
 {
@@ -671,11 +750,26 @@ int ocfs2_map_folio_blocks(struct folio *folio, u64 *p_blkno,
 
 #define OCFS2_MAX_CLUSTERS_PER_PAGE	(PAGE_SIZE / OCFS2_MIN_CLUSTERSIZE)
 
+/*
+ * Describe a range of clusters whose extents are (or were just allocated as)
+ * unwritten, and which a direct write is going to convert once its io has
+ * finished (see ocfs2_dio_end_io_write()).
+ *
+ * The entry is linked on oi->ip_unwritten_list for as long as the dio is in
+ * flight, so that buffered writers see the clusters are already taken care of
+ * and do not zero them under the dio.  iomap gives ->end_io() nothing but the
+ * kiocb, so ue_owner is how the entries created by ->iomap_begin() are found
+ * again at end_io time: it is the kiocb which __iomap_dio_rw() was called with.
+ *
+ * ue_node is used to chain the entries on a private list: the wc during
+ * write_begin, a local list in end_io.
+ */
 struct ocfs2_unwrit
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__blockdev_direct_IO`
- 外部函数：`__filemap_get_folio`
- 外部函数：`bh_read_nowait`
- 外部函数：`block_commit_write`
- 外部函数：`block_read_full_folio`
- 外部函数：`brelse`
- 外部函数：`buffer_delay`
- 外部函数：`buffer_mapped`
- 外部函数：`buffer_new`
- 外部函数：`buffer_uptodate`
- 外部函数：`clean_bdev_bh_alias`
- 外部函数：`clear_buffer_new`
- 外部函数：`code`
- 外部函数：`cpu_to_le32`
- 外部函数：`cpu_to_le64`
- 外部函数：`create_empty_buffers`
- 外部函数：`down_read`
- 外部函数：`down_read_trylock`
- 外部函数：`down_write`
- 外部函数：`dquot_alloc_space_nodirty`
- 外部函数：`dquot_free_space`
- 外部函数：`file_inode`
- 外部函数：`flush_dcache_folio`
- 外部函数：`folio_buffers`
- 外部函数：`folio_fill_tail`
- 外部函数：`folio_get`
- 外部函数：`folio_lock`
- 外部函数：`folio_mark_accessed`
- 外部函数：`folio_mark_uptodate`
- 外部函数：`folio_pos`
- 外部函数：`folio_put`
- 外部函数：`folio_size`
- 外部函数：`folio_test_locked`
- 外部函数：`folio_test_uptodate`
- 外部函数：`folio_unlock`
- 外部函数：`folio_wait_stable`
- 外部函数：`folio_zero_range`
- 外部函数：`folio_zero_segment`
- 外部函数：`get_bh`
- 外部函数：`get_blocks`
- 外部函数：`i_blocksize`
- 外部函数：`i_size_read`
- 外部函数：`inode_get_mtime_nsec`
- 外部函数：`inode_get_mtime_sec`
- 外部函数：`inode_set_ctime_current`
- 外部函数：`inode_set_mtime_to_ts`
- 外部函数：`iov_iter_rw`
- 外部函数：`kfree`
- 外部函数：`kmalloc_obj`
- 外部函数：`kmap_local_folio`
- 外部函数：`kunmap_local`
- 外部函数：`le16_to_cpu`
- 外部函数：`list_add_tail`
- 外部函数：`list_del`
- 外部函数：`list_empty`
- 外部函数：`list_first_entry`
- 外部函数：`list_splice_tail_init`
- 外部函数：`map_bh`
- 外部函数：`mark_buffer_dirty`
- 外部函数：`max`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`mlog`
- 外部函数：`mlog_bug_on_msg`
- 外部函数：`mlog_errno`
- 外部函数：`mlog_ratelimited`
- 外部函数：`ocfs2_add_inode_data`
- 外部函数：`ocfs2_add_inode_to_orphan`
- 外部函数：`ocfs2_align_clusters_to_page_index`
- 外部函数：`ocfs2_assure_trans_credits`
- 外部函数：`ocfs2_calc_extend_credits`
- 外部函数：`ocfs2_clusters_for_bytes`
- 外部函数：`ocfs2_clusters_to_blocks`
- 外部函数：`ocfs2_clusters_to_bytes`
- 外部函数：`ocfs2_commit_trans`
- 外部函数：`ocfs2_convert_inline_data_to_extents`
- 外部函数：`ocfs2_del_inode_from_orphan`
- 外部函数：`ocfs2_error`
- 外部函数：`ocfs2_extend_no_holes`
- 外部函数：`ocfs2_extent_map_get_blocks`
- 外部函数：`ocfs2_free_alloc_context`
- 外部函数：`ocfs2_get_clusters`
- 外部函数：`ocfs2_init_dealloc_ctxt`
- 外部函数：`ocfs2_init_dinode_extent_tree`
- 外部函数：`ocfs2_inode_lock`
- 外部函数：`ocfs2_inode_lock_with_folio`
- 外部函数：`ocfs2_inode_unlock`
- 外部函数：`ocfs2_iocb_clear_rw_locked`
- 外部函数：`ocfs2_iocb_is_rw_locked`
- 外部函数：`ocfs2_iocb_rw_locked_level`
- 外部函数：`ocfs2_is_refcount_inode`
- 外部函数：`ocfs2_jbd2_inode_add_write`
- 外部函数：`ocfs2_journal_access_di`
- 外部函数：`ocfs2_journal_dirty`
- 外部函数：`ocfs2_lock_allocators`
- 外部函数：`ocfs2_mark_extent_written`
- 外部函数：`ocfs2_max_inline_data_with_xattr`
- 外部函数：`ocfs2_pagemkwrite`
- 外部函数：`ocfs2_pages_per_cluster`
- 外部函数：`ocfs2_read_inode_block`
- 外部函数：`ocfs2_run_deallocs`
- 外部函数：`ocfs2_rw_unlock`
- 外部函数：`ocfs2_set_inode_data_inline`
- 外部函数：`ocfs2_should_order_data`
- 外部函数：`ocfs2_sparse_alloc`
- 外部函数：`ocfs2_start_trans`
- 外部函数：`ocfs2_supports_append_dio`
- 外部函数：`ocfs2_supports_inline_data`
- 外部函数：`ocfs2_unlock_folios`
- 外部函数：`ocfs2_update_inode_fsync_trans`
- 外部函数：`ocfs2_write`
- 外部函数：`ocfs2_zero_extend`
- 外部函数：`read_folio`
- 外部函数：`set_buffer_defer_completion`
- 外部函数：`set_buffer_new`
- 外部函数：`set_buffer_uptodate`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`task_pid_nr`
- 外部函数：`trace_ocfs2_bmap`
- 外部函数：`trace_ocfs2_readpage`
- 外部函数：`trace_ocfs2_try_to_write_inline_data`
- 外部函数：`try_to_free_buffers`
- 外部函数：`unlikely`
- 外部函数：`up_read`
- 外部函数：`up_write`
- 外部函数：`wait_on_buffer`
- 外部函数：`write_begin`
- 外部函数：`write_end`
- 大写宏：`AOP_TRUNCATED_PAGE`
- 大写宏：`BUG_ON`
- 大写宏：`DLM`
- 大写宏：`EAGAIN`
- 大写宏：`EIO`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`ENOSPC`
- 大写宏：`EROFS`
- 大写宏：`FGP_ACCESSED`
- 大写宏：`FGP_CREAT`
- 大写宏：`FGP_LOCK`
- 大写宏：`GFP_NOFS`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`INODE_CACHE`
- 大写宏：`INODE_JOURNAL`
- 大写宏：`IS_ERR`
- 大写宏：`ML_ERROR`
- 大写宏：`NEW`
- 大写宏：`NULL`
- 大写宏：`OCFS2_I`
- 大写宏：`OCFS2_INLINE_DATA_FL`
- 大写宏：`OCFS2_INODE_UPDATE_CREDITS`
- 大写宏：`OCFS2_JOURNAL_ACCESS_WRITE`
- 大写宏：`OCFS2_MIN_CLUSTERSIZE`
- 大写宏：`OCFS2_SB`
- 大写宏：`OCFS2_WRITE_BUFFER`
- 大写宏：`OCFS2_WRITE_DIRECT`
- 大写宏：`OCFS2_WRITE_MMAP`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PTR_ERR`
- 大写宏：`READ`
- 大写宏：`RESTART_TRANS`
- 大写宏：`TODO`
- 大写宏：`UINT_MAX`
- 大写宏：`UNWRITTEN`
- 大写宏：`WARN_ON`
- 大写宏：`WRITE`
- 大写宏：`XXX`
- 外部类型：`Above`
- 外部类型：`And`
- 外部类型：`Attach`
- 外部类型：`Because`
- 外部类型：`Callers`
- 外部类型：`Check`
- 外部类型：`Clear`
- 外部类型：`Direct`
- 外部类型：`Exit`
- 外部类型：`Fallback`
- 外部类型：`Figure`
- 外部类型：`For`
- 外部类型：`From`
- 外部类型：`Get`
- 外部类型：`Give`
- 外部类型：`Handle`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Inode`
- 外部类型：`It`
- 外部类型：`Lu`
- 外部类型：`Make`
- 外部类型：`May`
- 外部类型：`Must`
- 外部类型：`Needs`
- 外部类型：`Otherwise`
- 外部类型：`Parts`
- 外部类型：`Prepare`
- 外部类型：`So`
- 外部类型：`Take`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`Type`
- 外部类型：`Unlock`
- 外部类型：`We`
- 外部类型：`address_space`
- 外部类型：`address_space_operations`
- 外部类型：`buffer_head`
- 外部类型：`file`
- 外部类型：`folio`
- 外部类型：`get_block_t`
- 外部类型：`gfp_t`
- 外部类型：`handle_t`
- 外部类型：`inode`
- 外部类型：`iov_iter`
- 外部类型：`kiocb`
- 外部类型：`list_head`
- 外部类型：`loff_t`
- 外部类型：`ocfs2_alloc_context`
- 外部类型：`ocfs2_cached_dealloc_ctxt`
- 外部类型：`ocfs2_dinode`
- 外部类型：`ocfs2_extent_tree`
- 外部类型：`ocfs2_inode_info`
- 外部类型：`ocfs2_super`
- 外部类型：`ocfs2_write_type_t`
- 外部类型：`pid_t`
- 外部类型：`sector_t`
- 外部类型：`size_t`
- 外部类型：`ssize_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-d566406eb8` → 本草稿移入 `cases/defect/auto-linux-d566406eb8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
