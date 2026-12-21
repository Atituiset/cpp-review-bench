# auto-linux-aa1af7574a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#97fbce3c66002fb8ac4fb66c25050b1bb7ce19d7](https://github.com/torvalds/linux/commit/97fbce3c66002fb8ac4fb66c25050b1bb7ce19d7) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 62 |
| 编译错误数（gcc syntax-only） | 63（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #97fbce3c66002fb8ac4fb66c25050b1bb7ce19d7 (https://github.com/torvalds/linux/commit/97fbce3c66002fb8ac4fb66c25050b1bb7ce19d7)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 26；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 97fbce3c66002fb8ac4fb66c25050b1bb7ce19d7 Merge tag 'vfs-7.5-rc1.procfs' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -22,19 +22,27 @@
 
 static int seq_show(struct seq_file *m, void *v)
 {
+	struct inode *inode = file_inode(m->file);
 	struct files_struct *files = NULL;
-	int f_flags = 0, ret = -ENOENT;
+	int f_flags = 0, ret;
 	struct file *file = NULL;
 	struct task_struct *task;
 
-	task = get_proc_task(m->private);
+	task = get_proc_task(inode);
 	if (!task)
 		return -ENOENT;
 
+	ret = proc_exec_id_lock(m->file, task, m->private);
+	if (ret) {
+		put_task_struct(task);
+		return ret;
+	}
+
+	ret = -ENOENT;
 	task_lock(task);
 	files = task->files;
 	if (files) {
-		unsigned int fd = proc_fd(m->private);
+		unsigned int fd = proc_fd(inode);
 
 		spin_lock(&files->file_lock);
 		file = files_lookup_fd_locked(files, fd);
@@ -49,6 +57,7 @@ static int seq_show(struct seq_file *m, void *v)
 		spin_unlock(&files->file_lock);
 	}
 	task_unlock(task);
+	proc_exec_id_unlock(task);
 	put_task_struct(task);
 
 	if (ret)
@@ -74,7 +83,7 @@ static int seq_show(struct seq_file *m, void *v)
 
 static int seq_fdinfo_open(struct inode *inode, struct file *file)
 {
-	return single_open(file, seq_show, inode);
+	return proc_exec_id_single_open(inode, file, seq_show);
 }
 
 /*
@@ -109,7 +118,7 @@ static const struct file_operations proc_fdinfo_file_operations = {
 	.open		= seq_fdinfo_open,
 	.read		= seq_read,
 	.llseek		= seq_lseek,
-	.release	= single_release,
+	.release	= proc_exec_id_single_release,
 };
 
 static bool tid_fd_mode(struct task_struct *task, unsigned fd, fmode_t *mode)
@@ -240,28 +249,47 @@ static struct dentry *proc_lookupfd_common(struct inode *dir,
 	return result;
 }
 
+/* fget_task_next(), unless the task now runs a program the opener can't see */
+static struct file *proc_fd_next(struct file *file, struct task_struct *task,
+				 unsigned int *fd)
+{
+	struct file *f;
+	int err;
+
+	err = proc_exec_id_lock(file, task, file->private_data);
+	if (err)
+		return ERR_PTR(err);
+	f = fget_task_next(task, fd);
+	proc_exec_id_unlock(task);
+	return f;
+}
+
 static int proc_readfd_common(struct file *file, struct dir_context *ctx,
 			      instantiate_t instantiate)
 {
-	struct task_struct *p = get_proc_task(file_inode(file));
+	struct task_struct *p __free(put_task) = NULL;
 	unsigned int fd;
 
+	p = get_proc_task(file_inode(file));
 	if (!p)
 		return -ENOENT;
 
 	if (!dir_emit_dots(file, ctx))
-		goto out;
+		return 0;
 
 	for (fd = ctx->pos - 2;; fd++) {
 		struct file *f;
 		struct fd_data data;
 		char name[10 + 1];
 		unsigned int len;
 
-		f = fget_task_next(p, &fd);
+		/* Don't hold off execve() across the copy to userspace. */
+		f = proc_fd_next(file, p, &fd);
+		if (IS_ERR(f))
+			return PTR_ERR(f);
 		ctx->pos = fd + 2LL;
 		if (!f)
-			break;
+			return 0;
 		data.mode = f->f_mode;
 		fput(f);
 		data.fd = fd;
@@ -270,12 +298,9 @@ static int proc_readfd_common(struct file *file, struct dir_context *ctx,
 		if (!proc_fill_cache(file, ctx,
 				     name, len, instantiate, p,
 				     &data))
-			break;
+			return 0;
 		cond_resched();
 	}
-out:
-	put_task_struct(p);
-	return 0;
 }
 
 static int proc_readfd_count(struct inode *inode, loff_t *count)
@@ -308,6 +333,8 @@ static int proc_fd_iterate(struct file *file, struct dir_context *ctx)
 }
 
 const struct file_operations proc_fd_operations = {
+	.open		= proc_exec_id_dir_open,
+	.release	= proc_exec_id_dir_release,
 	.read		= generic_read_dir,
 	.iterate_shared	= proc_fd_iterate,
 	.llseek		= generic_file_llseek,
@@ -321,25 +348,25 @@ static struct dentry *proc_lookupfd(struct inode *dir, struct dentry *dentry,
 
 /*
  * /proc/pid/fd needs a special permission handler so that a process can still
- * access /proc/self/fd after it has executed a setuid().
+ * access /proc/self/fd after it has executed a setuid(). A lookup that starts
+ * at a descriptor for the directory skips pid_revalidate(), so refresh the
+ * owner here.
  */
 int proc_fd_permission(const struct mnt_idmap *idmap,
 		       struct inode *inode, int mask)
 {
 	struct task_struct *p;
-	int rv;
 
-	rv = gener
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bitmap_weight`
- 外部函数：`cond_resched`
- 外部函数：`d_inode`
- 外部函数：`dir_emit_dots`
- 外部函数：`fget_task`
- 外部函数：`fget_task_next`
- 外部函数：`file_inode`
- 外部函数：`files_fdtable`
- 外部函数：`files_lookup_fd_locked`
- 外部函数：`fput`
- 外部函数：`generic_fillattr`
- 外部函数：`generic_permission`
- 外部函数：`get_proc_task`
- 外部函数：`path_get`
- 外部函数：`pid_task`
- 外部函数：`proc_fd`
- 外部函数：`proc_fd_permission`
- 外部函数：`proc_fill_cache`
- 外部函数：`proc_pid`
- 外部函数：`proc_pid_make_inode`
- 外部函数：`proc_splice_unmountable`
- 外部函数：`put_task_struct`
- 外部函数：`rcu_read_lock`
- 外部函数：`rcu_read_unlock`
- 外部函数：`same_thread_group`
- 外部函数：`security_task_to_inode`
- 外部函数：`seq_fdinfo_open`
- 外部函数：`single_open`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`task_dump_owner`
- 外部函数：`task_lock`
- 外部函数：`task_unlock`
- 大写宏：`ENOENT`
- 大写宏：`ERR_PTR`
- 大写宏：`FMODE_READ`
- 大写宏：`FMODE_WRITE`
- 大写宏：`NULL`
- 大写宏：`PIDTYPE_PID`
- 大写宏：`PROC_I`
- 大写宏：`S_IFLNK`
- 大写宏：`S_IFREG`
- 大写宏：`S_IRUGO`
- 大写宏：`S_IRUSR`
- 大写宏：`S_ISLNK`
- 大写宏：`S_IWUSR`
- 大写宏：`S_IXUSR`
- 外部类型：`dentry`
- 外部类型：`dir_context`
- 外部类型：`fdtable`
- 外部类型：`file`
- 外部类型：`file_operations`
- 外部类型：`files_struct`
- 外部类型：`fmode_t`
- 外部类型：`inode`
- 外部类型：`instantiate_t`
- 外部类型：`kstat`
- 外部类型：`loff_t`
- 外部类型：`mnt_idmap`
- 外部类型：`path`
- 外部类型：`proc_inode`
- 外部类型：`seq_file`
- 外部类型：`task_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-aa1af7574a` → 本草稿移入 `cases/defect/auto-linux-aa1af7574a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
