# auto-linux-8fc441319c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0](https://github.com/torvalds/linux/commit/0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 46 |
| 编译错误数（gcc syntax-only） | 65（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0 (https://github.com/torvalds/linux/commit/0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 919；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0ddb4dbd5ec9ca6bb74d2b820531c14dcd40dbf0 Merge tag 'fuse-fixes-7.4-rc7' of git://git.kernel.org/pub/scm/linux/kernel/git/mszeredi/fuse :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -915,18 +915,31 @@ static int fuse_create_open(const struct mnt_idmap *idmap, struct inode *dir,
 	d_instantiate(entry, inode);
 	fuse_change_entry_timeout(entry, &outentry);
 	fuse_dir_changed(dir);
-	err = generic_file_open(inode, file);
-	if (!err) {
-		file->private_data = ff;
-		err = finish_open(file, entry, fuse_finish_open);
+	/* No truncate for DAX yet */
+	if (fm->fc->atomic_o_trunc && trunc && FUSE_IS_EXTMAP_DAX(inode)) {
+		err = -EINVAL;
+	} else {
+		err = generic_file_open(inode, file);
+		if (!err) {
+			file->private_data = ff;
+			err = finish_open(file, entry, fuse_finish_open);
+		}
 	}
 	if (err) {
-		fi = get_fuse_inode(inode);
-		fuse_sync_release(fi, ff, flags);
+		if (!(file->f_mode & FMODE_OPENED)) {
+			/*
+			 * Only release ff here if the file was not opened.  If
+			 * finish_open() failed after having set FMODE_OPENED, then the
+			 * VFS owns the file and will call fuse_release(), which
+			 * releases ff.
+			 */
+			fi = get_fuse_inode(inode);
+			fuse_sync_release(fi, ff, flags);
+		}
 	} else {
 		if (fm->fc->atomic_o_trunc && trunc)
 			truncate_pagecache(inode, 0);
-		else if (!(ff->open_flags & FOPEN_KEEP_CACHE))
+		else if (!(ff->open_flags & FOPEN_KEEP_CACHE) && !IS_DAX(inode))
 			invalidate_inode_pages2(inode->i_mapping);
 	}
 	return err;
@@ -2185,7 +2198,7 @@ int fuse_do_setattr(const struct mnt_idmap *idmap, struct dentry *dentry,
 		err = fuse_vdax_break_layouts(inode, 0, -1);
 		if (err)
 			goto unlock;
-	} else if (IS_DAX(inode) && is_truncate) {
+	} else if (FUSE_IS_EXTMAP_DAX(inode) && is_truncate) {
 		/* No truncate for DAX yet */
 		return -EINVAL;
 	}
@@ -2290,8 +2303,14 @@ int fuse_do_setattr(const struct mnt_idmap *idmap, struct dentry *dentry,
 				      fuse_get_cache_mask(inode), 0);
 	oldsize = inode->i_size;
 	/* see the comment in fuse_change_attributes() */
-	if (!is_wb || is_truncate)
+	if ((!is_wb || is_truncate) && oldsize != outarg.attr.size) {
+		if (!fuse_size_change_allowed(inode)) {
+			spin_unlock(&fi->lock);
+			err = -EIO;
+			goto error;
+		}
 		i_size_write(inode, outarg.attr.size);
+	}
 
 	if (is_truncate) {
 		/* NOTE: this may release/reacquire fi->lock */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`d_instantiate`
- 外部函数：`finish_open`
- 外部函数：`fuse_change_attributes`
- 外部函数：`fuse_get_cache_mask`
- 外部函数：`fuse_sync_release`
- 外部函数：`fuse_vdax_break_layouts`
- 外部函数：`generic_file_open`
- 外部函数：`get_fuse_conn_super`
- 外部函数：`get_fuse_inode`
- 外部函数：`get_jiffies_64`
- 外部函数：`hash_ptr`
- 外部函数：`i_size_write`
- 外部函数：`inode_maybe_inc_iversion`
- 外部函数：`invalidate_inode_pages2`
- 外部函数：`min_t`
- 外部函数：`rb_entry`
- 外部函数：`rb_erase`
- 外部函数：`rb_insert_color`
- 外部函数：`rb_link_node`
- 外部函数：`set_mask_bits`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`timespec64_to_jiffies`
- 外部函数：`truncate_pagecache`
- 大写宏：`DAX`
- 大写宏：`DCACHE_OP_DELETE`
- 大写宏：`EINVAL`
- 大写宏：`FOPEN_KEEP_CACHE`
- 大写宏：`FUSE_STATX_MODDIR`
- 大写宏：`IS_DAX`
- 大写宏：`NOTE`
- 大写宏：`NSEC_PER_SEC`
- 大写宏：`NULL`
- 大写宏：`RB_CLEAR_NODE`
- 大写宏：`RB_EMPTY_NODE`
- 外部类型：`Don`
- 外部类型：`Mess`
- 外部类型：`No`
- 外部类型：`dentry`
- 外部类型：`fuse_conn`
- 外部类型：`fuse_dentry`
- 外部类型：`fuse_entry_out`
- 外部类型：`inode`
- 外部类型：`rb_node`
- 外部类型：`rb_root`
- 外部类型：`spinlock_t`
- 外部类型：`timespec64`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-8fc441319c` → 本草稿移入 `cases/defect/auto-linux-8fc441319c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
