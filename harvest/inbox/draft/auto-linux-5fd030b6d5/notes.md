# auto-linux-5fd030b6d5

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#13de73abd1005327054d7f574099a7af6e52f7e6](https://github.com/torvalds/linux/commit/13de73abd1005327054d7f574099a7af6e52f7e6) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 63 |
| 编译错误数（gcc syntax-only） | 50（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #13de73abd1005327054d7f574099a7af6e52f7e6 (https://github.com/torvalds/linux/commit/13de73abd1005327054d7f574099a7af6e52f7e6)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 751；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 13de73abd1005327054d7f574099a7af6e52f7e6 fsnotify: don't speculate past inotify/fanotify fd type checks :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -718,6 +718,7 @@ SYSCALL_DEFINE3(inotify_add_watch, int, fd, const char __user *, pathname,
 		u32, mask)
 {
 	struct fsnotify_group *group;
+	struct file *file;
 	struct inode *inode;
 	struct path path;
 	int ret;
@@ -748,7 +749,8 @@ SYSCALL_DEFINE3(inotify_add_watch, int, fd, const char __user *, pathname,
 		return -EINVAL;
 
 	/* verify that this is indeed an inotify instance */
-	if (unlikely(fd_file(f)->f_op != &inotify_fops))
+	file = verify_file(fd_file(f), &inotify_fops);
+	if (unlikely(!file))
 		return -EINVAL;
 
 	if (!(mask & IN_DONT_FOLLOW))
@@ -763,7 +765,7 @@ SYSCALL_DEFINE3(inotify_add_watch, int, fd, const char __user *, pathname,
 
 	/* inode held in place by reference to path; group by fget on fd */
 	inode = path.dentry->d_inode;
-	group = fd_file(f)->private_data;
+	group = file->private_data;
 
 	/* create/update an inode mark */
 	ret = inotify_update_watch(group, inode, mask);
@@ -775,16 +777,18 @@ SYSCALL_DEFINE2(inotify_rm_watch, int, fd, __s32, wd)
 {
 	struct fsnotify_group *group;
 	struct inotify_inode_mark *i_mark;
+	struct file *file;
 	CLASS(fd, f)(fd);
 
 	if (fd_empty(f))
 		return -EBADF;
 
 	/* verify that this is indeed an inotify instance */
-	if (unlikely(fd_file(f)->f_op != &inotify_fops))
+	file = verify_file(fd_file(f), &inotify_fops);
+	if (unlikely(!file))
 		return -EINVAL;
 
-	group = fd_file(f)->private_data;
+	group = file->private_data;
 
 	i_mark = inotify_idr_find(group, wd);
 	if (unlikely(!i_mark))
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert_spin_locked`
- 外部函数：`container_of`
- 外部函数：`dec_inotify_watches`
- 外部函数：`fd_empty`
- 外部函数：`fd_file`
- 外部函数：`fsnotify_add_inode_mark_locked`
- 外部函数：`fsnotify_find_inode_mark`
- 外部函数：`fsnotify_find_mark`
- 外部函数：`fsnotify_get_mark`
- 外部函数：`fsnotify_group_lock`
- 外部函数：`fsnotify_group_unlock`
- 外部函数：`fsnotify_init_mark`
- 外部函数：`fsnotify_put_mark`
- 外部函数：`fsnotify_recalc_mask`
- 外部函数：`idr_alloc_cyclic`
- 外部函数：`idr_find`
- 外部函数：`idr_preload`
- 外部函数：`idr_preload_end`
- 外部函数：`idr_remove`
- 外部函数：`inc_inotify_watches`
- 外部函数：`kmem_cache_alloc`
- 外部函数：`printk`
- 外部函数：`refcount_read`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`unlikely`
- 大写宏：`BUG`
- 大写宏：`BUG_ON`
- 大写宏：`CLASS`
- 大写宏：`EBADF`
- 大写宏：`EEXIST`
- 大写宏：`EINVAL`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`ENOSPC`
- 大写宏：`FSNOTIFY_MARK_FLAG_EXCL_UNLINK`
- 大写宏：`FSNOTIFY_MARK_FLAG_IN_ONESHOT`
- 大写宏：`FS_EVENT_ON_CHILD`
- 大写宏：`FS_UNMOUNT`
- 大写宏：`GFP_KERNEL`
- 大写宏：`GFP_NOWAIT`
- 大写宏：`INOTIFY_USER_MASK`
- 大写宏：`IN_DONT_FOLLOW`
- 大写宏：`IN_EXCL_UNLINK`
- 大写宏：`IN_MASK_ADD`
- 大写宏：`IN_MASK_CREATE`
- 大写宏：`IN_ONESHOT`
- 大写宏：`KERN_ERR`
- 大写宏：`NULL`
- 大写宏：`S_ISDIR`
- 大写宏：`WARN_ONCE`
- 外部类型：`All`
- 外部类型：`Everything`
- 外部类型：`Lets`
- 外部类型：`One`
- 外部类型：`Removed`
- 外部类型：`We`
- 外部类型：`fsnotify_group`
- 外部类型：`fsnotify_mark`
- 外部类型：`idr`
- 外部类型：`inode`
- 外部类型：`inotify_inode_mark`
- 外部类型：`path`
- 外部类型：`spinlock_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5fd030b6d5` → 本草稿移入 `cases/defect/auto-linux-5fd030b6d5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
