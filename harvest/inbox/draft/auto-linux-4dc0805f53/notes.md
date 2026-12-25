# auto-linux-4dc0805f53

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#a79543c10b2022bbe6bc557a4c2f945f3b959e9e](https://github.com/torvalds/linux/commit/a79543c10b2022bbe6bc557a4c2f945f3b959e9e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 176 |
| 编译错误数（gcc syntax-only） | 144（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a79543c10b2022bbe6bc557a4c2f945f3b959e9e (https://github.com/torvalds/linux/commit/a79543c10b2022bbe6bc557a4c2f945f3b959e9e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1985；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a79543c10b2022bbe6bc557a4c2f945f3b959e9e Merge tag 'gfs2-for-7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/gfs2/linux-gfs2 :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -88,6 +88,20 @@ static int gfs2_unstuffer_folio(struct gfs2_inode *ip, struct buffer_head *dibh,
 	return 0;
 }
 
+/* Callers hold i_rw_mutex for write; gfs2_iomap_valid() reads locklessly. */
+static u64 gfs2_update_mapping_seq(struct gfs2_inode *ip)
+{
+	u64 seq = ip->i_mapping_seq + 1;
+
+	WRITE_ONCE(ip->i_mapping_seq, seq);
+	return seq;
+}
+
+static bool gfs2_iomap_valid(struct inode *inode, const struct iomap *iomap)
+{
+	return iomap->validity_cookie == READ_ONCE(GFS2_I(inode)->i_mapping_seq);
+}
+
 static int __gfs2_unstuff_inode(struct gfs2_inode *ip, struct folio *folio)
 {
 	struct inode *inode = &ip->i_inode;
@@ -167,6 +181,8 @@ int gfs2_unstuff_dinode(struct gfs2_inode *ip)
 	if (IS_ERR(folio))
 		goto out;
 	error = __gfs2_unstuff_inode(ip, folio);
+	if (!error)
+		gfs2_update_mapping_seq(ip);
 	folio_unlock(folio);
 	folio_put(folio);
 out:
@@ -780,6 +796,7 @@ static int __gfs2_iomap_alloc(struct inode *inode, struct iomap *iomap,
 	ip->i_height = mp->mp_fheight;
 	gfs2_add_inode_blocks(&ip->i_inode, alloced);
 	gfs2_dinode_out(ip, dibh->b_data);
+	iomap->validity_cookie = gfs2_update_mapping_seq(ip);
 out:
 	up_write(&ip->i_rw_mutex);
 	return ret;
@@ -862,6 +879,7 @@ static int __gfs2_iomap_get(struct inode *inode, loff_t pos, loff_t length,
 		return -EINVAL;
 
 	down_read(&ip->i_rw_mutex);
+	iomap->validity_cookie = READ_ONCE(ip->i_mapping_seq);
 
 	ret = gfs2_meta_inode_buffer(ip, &dibh);
 	if (ret)
@@ -1011,9 +1029,18 @@ static void gfs2_iomap_put_folio(struct inode *inode, loff_t pos,
 	}
 }
 
+/*
+ * gfs2 holds the inode glock of the affected inode across iomap operations.
+ * This prevents mappings from being invalidated, so .iomap_valid doesn't need
+ * to be wired up here.
+ *
+ * The one exception is writeback; see gfs2_writeback_range() for that.
+ */
+
 const struct iomap_write_ops gfs2_iomap_write_ops = {
 	.get_folio = gfs2_iomap_get_folio,
 	.put_folio = gfs2_iomap_put_folio,
+	/* .iomap_valid = gfs2_iomap_valid, */
 };
 
 static int gfs2_iomap_begin_write(struct inode *inode, loff_t pos,
@@ -1627,6 +1654,7 @@ static int sweep_bh_for_rgrps(struct gfs2_inode *ip, struct gfs2_holder *rd_gh,
 			gfs2_trans_add_meta(gl, dibh);
 			gfs2_dinode_out(ip, dibh->b_data);
 			brelse(dibh);
+			gfs2_update_mapping_seq(ip);
 			up_write(&ip->i_rw_mutex);
 			gfs2_trans_end(sdp);
 			buf_in_tr = false;
@@ -1981,24 +2009,30 @@ static int punch_hole(struct gfs2_inode *ip, u64 offset, u64 length)
 		}
 	}
 
+out:
 	if (btotal) {
-		if (current->journal_info == NULL) {
-			ret = gfs2_trans_begin(sdp, RES_DINODE + RES_STATFS +
-					       RES_QUOTA, 0);
-			if (ret)
-				goto out;
+		if (current->journal_info) {
+			gfs2_update_mapping_seq(ip);
+		} else {
+			int ret2;
+
+			ret2 = gfs2_trans_begin(sdp, RES_DINODE + RES_STATFS +
+						RES_QUOTA, 0);
+			if (ret2) {
+				if (!ret)
+					ret = ret2;
+				goto out2;
+			}
 			down_write(&ip->i_rw_mutex);
 		}
 		gfs2_statfs_change(sdp, 0, +btotal, 0);
 		gfs2_quota_change(ip, -(s64)btotal, inode->i_uid, inode->i_gid);
 		inode_set_mtime_to_ts(inode, inode_set_ctime_current(inode));
 		gfs2_trans_add_meta(gl, dibh);
 		gfs2_dinode_out(ip, dibh->b_data);
-		up_write(&ip->i_rw_mutex);
-		gfs2_trans_end(sdp);
 	}
 
-out:
+out2:
 	if (gfs2_holder_initialized(&rd_gh))
 		gfs2_glock_dq_uninit(&rd_gh);
 	if (current->journal_info) {
@@ -2520,7 +2554,8 @@ static ssize_t gfs2_writeback_range(struct iomap_writepage_ctx *wpc,
 		return -EIO;
 
 	if (offset < wpc->iomap.offset ||
-	    offset >= wpc->iomap.offset + wpc->iomap.length) {
+	    offset >= wpc->iomap.offset + wpc->iomap.length ||
+	    !gfs2_iomap_valid(wpc->inode, &wpc->iomap)) {
 		int ret;
 
 		memset(&wpc->iomap, 0, sizeof(wpc->iomap));
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__gfs2_free_blocks`
- 外部函数：`__mark_inode_dirty`
- 外部函数：`atomic_read`
- 外部函数：`be64_to_cpu`
- 外部函数：`bh_submit`
- 外部函数：`brelse`
- 外部函数：`buffer_uptodate`
- 外部函数：`cond_resched`
- 外部函数：`corruption`
- 外部函数：`cpu_to_be64`
- 外部函数：`do_div`
- 外部函数：`down_read`
- 外部函数：`down_write`
- 外部函数：`filemap_grab_folio`
- 外部函数：`folio_put`
- 外部函数：`folio_unlock`
- 外部函数：`fs_emerg`
- 外部函数：`function`
- 外部函数：`get_bh`
- 外部函数：`gfs2_add_inode_blocks`
- 外部函数：`gfs2_alloc_blocks`
- 外部函数：`gfs2_assert_withdraw`
- 外部函数：`gfs2_blk2rgrpd`
- 外部函数：`gfs2_buffer_clear_tail`
- 外部函数：`gfs2_buffer_copy_tail`
- 外部函数：`gfs2_dinode_out`
- 外部函数：`gfs2_get_inode_blocks`
- 外部函数：`gfs2_getbuf`
- 外部函数：`gfs2_glock2rgrp`
- 外部函数：`gfs2_glock_dq_uninit`
- 外部函数：`gfs2_glock_is_locked_by_me`
- 外部函数：`gfs2_glock_nq_init`
- 外部函数：`gfs2_holder_initialized`
- 外部函数：`gfs2_holder_mark_uninitialized`
- 外部函数：`gfs2_inode_glock`
- 外部函数：`gfs2_inplace_release`
- 外部函数：`gfs2_inplace_reserve`
- 外部函数：`gfs2_is_jdata`
- 外部函数：`gfs2_is_stuffed`
- 外部函数：`gfs2_max_stuffed_size`
- 外部函数：`gfs2_meta_buffer`
- 外部函数：`gfs2_meta_inode_buffer`
- 外部函数：`gfs2_meta_new`
- 外部函数：`gfs2_metatype_check`
- 外部函数：`gfs2_metatype_set`
- 外部函数：`gfs2_quota_change`
- 外部函数：`gfs2_quota_hold`
- 外部函数：`gfs2_quota_lock_check`
- 外部函数：`gfs2_quota_unhold`
- 外部函数：`gfs2_quota_unlock`
- 外部函数：`gfs2_rg_blocks`
- 外部函数：`gfs2_rindex_update`
- 外部函数：`gfs2_rs_active`
- 外部函数：`gfs2_rs_deltree`
- 外部函数：`gfs2_statfs_change`
- 外部函数：`gfs2_trans_add_databufs`
- 外部函数：`gfs2_trans_add_meta`
- 外部函数：`gfs2_trans_begin`
- 外部函数：`gfs2_trans_end`
- 外部函数：`gfs2_trans_remove_revoke`
- 外部函数：`gfs2_write_calc_reserv`
- 外部函数：`height`
- 外部函数：`i_blocksize`
- 外部函数：`i_size_read`
- 外部函数：`inode_set_ctime_current`
- 外部函数：`inode_set_mtime_to_ts`
- 外部函数：`iomap_get_folio`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`offset_in_folio`
- 外部函数：`one`
- 外部函数：`put_bh`
- 外部函数：`rgrp_contains_block`
- 外部函数：`transaction`
- 外部函数：`trylock_buffer`
- 外部函数：`unlikely`
- 外部函数：`unlock_buffer`
- 外部函数：`up_read`
- 外部函数：`up_write`
- 外部函数：`walker`
- 大写宏：`ALLOC_DATA`
- 大写宏：`ALLOC_GROW_DEPTH`
- 大写宏：`ALLOC_GROW_HEIGHT`
- 大写宏：`ALLOC_UNSTUFF`
- 大写宏：`BUG_ON`
- 大写宏：`CREATE`
- 大写宏：`DEALLOC_DONE`
- 大写宏：`DEALLOC_FILL_MP`
- 大写宏：`DEALLOC_MP_FULL`
- 大写宏：`DEALLOC_MP_LOWER`
- 大写宏：`DIV_ROUND_UP_ULL`
- 大写宏：`EINVAL`
- 大写宏：`EIO`
- 大写宏：`ENOENT`
- 大写宏：`ERR_PTR`
- 大写宏：`GFS2_DIF_EXHASH`
- 大写宏：`GFS2_FORMAT_IN`
- 大写宏：`GFS2_I`
- 大写宏：`GFS2_MAX_META_HEIGHT`
- 大写宏：`GFS2_METATYPE_DI`
- 大写宏：`GFS2_METATYPE_IN`
- 大写宏：`GFS2_SB`
- 大写宏：`IOMAP_DIRECT`
- 大写宏：`IOMAP_F_MERGED`
- 大写宏：`IOMAP_F_NEW`
- 大写宏：`IOMAP_F_PRIVATE`
- 大写宏：`IOMAP_HOLE`
- 大写宏：`IOMAP_INLINE`
- 大写宏：`IOMAP_MAPPED`
- 大写宏：`IOMAP_NULL_ADDR`
- 大写宏：`IOMAP_REPORT`
- 大写宏：`IOMAP_WRITE`
- 大写宏：`IS_ERR`
- 大写宏：`I_DIRTY_DATASYNC`
- 大写宏：`LM_FLAG_NODE_SCOPE`
- 大写宏：`LM_ST_EXCLUSIVE`
- 大写宏：`NO_GID_QUOTA_CHANGE`
- 大写宏：`NO_UID_QUOTA_CHANGE`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`REQ_META`
- 大写宏：`REQ_OP_READ`
- 大写宏：`REQ_PRIO`
- 大写宏：`REQ_RAHEAD`
- 大写宏：`RES_DINODE`
- 大写宏：`RES_INDIRECT`
- 大写宏：`RES_QUOTA`
- 大写宏：`RES_STATFS`
- 大写宏：`TBD`
- 大写宏：`WALK_CONTINUE`
- 大写宏：`WALK_FOLLOW`
- 大写宏：`WALK_STOP`
- 外部类型：`Adjust`
- 外部类型：`Advance`
- 外部类型：`Back`
- 外部类型：`Below`
- 外部类型：`Bottom`
- 外部类型：`Building`
- 外部类型：`Clip`
- 外部类型：`Decrease`
- 外部类型：`Every`
- 外部类型：`Fill`
- 外部类型：`For`
- 外部类型：`Growing`
- 外部类型：`Here`
- 外部类型：`If`
- 外部类型：`Increase`
- 外部类型：`Must`
- 外部类型：`Need`
- 外部类型：`Next`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`On`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Truncate`
- 外部类型：`Walk`
- 外部类型：`We`
- 外部类型：`Writing`
- 外部类型：`buffer_head`
- 外部类型：`folio`
- 外部类型：`gfs2_alloc_parms`
- 外部类型：`gfs2_dinode`
- 外部类型：`gfs2_glock`
- 外部类型：`gfs2_holder`
- 外部类型：`gfs2_inode`
- 外部类型：`gfs2_meta_header`
- 外部类型：`gfs2_rgrpd`
- 外部类型：`gfs2_sbd`
- 外部类型：`gfs2_trans`
- 外部类型：`inode`
- 外部类型：`iomap`
- 外部类型：`iomap_iter`
- 外部类型：`iomap_write_ops`
- 外部类型：`loff_t`
- 外部类型：`sector_t`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-4dc0805f53` → 本草稿移入 `cases/defect/auto-linux-4dc0805f53/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
