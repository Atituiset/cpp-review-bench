# auto-linux-07c15a0351

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#28a23309c8e40d651faf4cc3cc9b71458a11b987](https://github.com/torvalds/linux/commit/28a23309c8e40d651faf4cc3cc9b71458a11b987) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 133 |
| 编译错误数（gcc syntax-only） | 125（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #28a23309c8e40d651faf4cc3cc9b71458a11b987 (https://github.com/torvalds/linux/commit/28a23309c8e40d651faf4cc3cc9b71458a11b987)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 28a23309c8e40d651faf4cc3cc9b71458a11b987 Merge tag 'for-7.4-rc5-tag' of git://git.kernel.org/pub/scm/linux/kernel/git/kdave/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1297,6 +1297,8 @@ void btrfs_free_fs_info(struct btrfs_fs_info *fs_info)
  * @objectid:	root id
  * @anon_dev:	preallocated anonymous block device number for new roots,
  *		pass NULL for a new allocation.
+ *		If the ID is consumed, *@anon_dev is set to 0.
+ *		Otherwise the caller needs to release the ID.
  * @check_ref:	whether to check root item references, If true, return -ENOENT
  *		for orphan roots
  */
@@ -1385,11 +1387,20 @@ static struct btrfs_root *btrfs_get_root_ref(struct btrfs_fs_info *fs_info,
 	ret = btrfs_insert_fs_root(fs_info, root);
 	if (ret) {
 		if (ret == -EEXIST) {
+			/*
+			 * The preallocated anon_dev is still owned by the
+			 * caller, don't let btrfs_put_root() free it.
+			 */
+			if (anon_dev && *anon_dev)
+				root->anon_dev = 0;
 			btrfs_put_root(root);
 			goto again;
 		}
 		goto fail;
 	}
+	/* The new root owns the preallocated anon_dev now. */
+	if (anon_dev)
+		*anon_dev = 0;
 	return root;
 fail:
 	/*
@@ -1424,6 +1435,8 @@ struct btrfs_root *btrfs_get_fs_root(struct btrfs_fs_info *fs_info,
  * @objectid:	tree objectid
  * @anon_dev:	if NULL, allocate a new anonymous block device or use the
  *		parameter value if not NULL
+ *		Check the comment of btrfs_get_root_ref() on the lifespan
+ *		of @anon_dev if not NULL.
  */
 struct btrfs_root *btrfs_get_new_fs_root(struct btrfs_fs_info *fs_info,
 					 u64 objectid, dev_t *anon_dev)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atomic_set`
- 外部函数：`btrfs_comp_cpu_keys`
- 外部函数：`btrfs_crit`
- 外部函数：`btrfs_err_rl`
- 外部函数：`btrfs_extent_io_tree_init`
- 外部函数：`btrfs_find_create_tree_block`
- 外部函数：`btrfs_find_root`
- 外部函数：`btrfs_header_generation`
- 外部函数：`btrfs_header_owner`
- 外部函数：`btrfs_init_root_block_rsv`
- 外部函数：`btrfs_is_testing`
- 外部函数：`btrfs_put_root`
- 外部函数：`btrfs_qgroup_init_swapped_blocks`
- 外部函数：`btrfs_read_extent_buffer`
- 外部函数：`btrfs_root_bytenr`
- 外部函数：`btrfs_root_generation`
- 外部函数：`btrfs_root_id`
- 外部函数：`btrfs_root_level`
- 外部函数：`btrfs_root_node`
- 外部函数：`btrfs_verify_level_key`
- 外部函数：`clear_extent_buffer_uptodate`
- 外部函数：`container_of`
- 外部函数：`extent_buffer_uptodate`
- 外部函数：`free_extent_buffer_stale`
- 外部函数：`init_waitqueue_head`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add_tail`
- 外部函数：`mutex_init`
- 外部函数：`rb_entry`
- 外部函数：`rb_find`
- 外部函数：`read_lock`
- 外部函数：`read_unlock`
- 外部函数：`refcount_set`
- 外部函数：`spin_lock`
- 外部函数：`spin_lock_init`
- 外部函数：`spin_unlock`
- 外部函数：`unlikely`
- 外部函数：`xa_init`
- 大写宏：`ASSERT`
- 大写宏：`BTRFS_PATH_AUTO_FREE`
- 大写宏：`BTRFS_TREE_LOG_OBJECTID`
- 大写宏：`BTRFS_TREE_RELOC_OBJECTID`
- 大写宏：`CONFIG_BTRFS_DEBUG`
- 大写宏：`EIO`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`ERR_PTR`
- 大写宏：`EUCLEAN`
- 大写宏：`GFP_NOFS`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IO_TREE_LOG_CSUM_RANGE`
- 大写宏：`IO_TREE_ROOT_DIRTY_LOG_PAGES`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`RB_CLEAR_NODE`
- 外部类型：`For`
- 外部类型：`On`
- 外部类型：`btrfs_eb_prealloc`
- 外部类型：`btrfs_fs_info`
- 外部类型：`btrfs_key`
- 外部类型：`btrfs_path`
- 外部类型：`btrfs_root`
- 外部类型：`btrfs_tree_parent_check`
- 外部类型：`extent_buffer`
- 外部类型：`gfp_t`
- 外部类型：`rb_node`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-07c15a0351` → 本草稿移入 `cases/defect/auto-linux-07c15a0351/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
