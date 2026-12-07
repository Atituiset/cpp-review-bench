# auto-linux-1416a584ab

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#530b1298053f061019cf07dc73e77ddd1448e96d](https://github.com/torvalds/linux/commit/530b1298053f061019cf07dc73e77ddd1448e96d) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 189 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #530b1298053f061019cf07dc73e77ddd1448e96d (https://github.com/torvalds/linux/commit/530b1298053f061019cf07dc73e77ddd1448e96d)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 8961；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 530b1298053f061019cf07dc73e77ddd1448e96d Merge tag 'trace-v7.4-rc5' of git://git.kernel.org/pub/scm/linux/kernel/git/trace/linux-trace :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -42,6 +42,7 @@
 #include <linux/init.h>
 #include <linux/panic_notifier.h>
 #include <linux/poll.h>
+#include <linux/file.h>
 #include <linux/nmi.h>
 #include <linux/fs.h>
 #include <linux/trace.h>
@@ -574,29 +575,26 @@ void trace_set_ring_buffer_expanded(struct trace_array *tr)
 	tr->ring_buffer_expanded = true;
 }
 
+static int __trace_array_destroy(struct trace_array *this_tr, const char *name,
+				 bool from_autoremove);
+
 static void trace_array_autoremove(struct work_struct *work)
 {
 	struct trace_array *tr = container_of(work, struct trace_array, autoremove_work);
 
-	trace_array_destroy(tr);
+	__trace_array_destroy(tr, NULL, true);
 }
 
 static struct workqueue_struct *autoremove_wq;
 
 static void trace_array_kick_autoremove(struct trace_array *tr)
 {
-	if (autoremove_wq)
-		queue_work(autoremove_wq, &tr->autoremove_work);
-}
+	lockdep_assert_held(&trace_types_lock);
 
-static void trace_array_cancel_autoremove(struct trace_array *tr)
-{
-	/*
-	 * Since this can be called inside trace_array_autoremove(),
-	 * it has to avoid deadlock of the workqueue.
-	 */
-	if (work_pending(&tr->autoremove_work))
-		cancel_work_sync(&tr->autoremove_work);
+	if (autoremove_wq && !tr->autoremove_queued) {
+		tr->autoremove_queued = true;
+		queue_work(autoremove_wq, &tr->autoremove_work);
+	}
 }
 
 static void trace_array_init_autoremove(struct trace_array *tr)
@@ -619,8 +617,10 @@ LIST_HEAD(ftrace_trace_arrays);
 
 static int __trace_array_get(struct trace_array *this_tr)
 {
-	/* When free_on_close is set, this is not available anymore. */
-	if (autoremove_wq && this_tr->free_on_close)
+	lockdep_assert_held(&trace_types_lock);
+
+	/* Once autoremove is queued, this is not available anymore. */
+	if (this_tr->autoremove_queued)
 		return -ENODEV;
 
 	this_tr->ref++;
@@ -5339,8 +5339,8 @@ trace_poll(struct trace_iterator *iter, struct file *filp, poll_table *poll_tabl
 {
 	struct trace_array *tr = iter->tr;
 
-	/* Iterators are static, they should be filled or empty */
-	if (trace_buffer_iter(iter, iter->cpu_file))
+	/* Iterators and readonly instances are static, they are filled or empty */
+	if (trace_buffer_iter(iter, iter->cpu_file) || trace_array_is_readonly(tr))
 		return EPOLLIN | EPOLLRDNORM;
 
 	if (tr->trace_flags & TRACE_ITER(BLOCK))
@@ -5369,6 +5369,13 @@ static int tracing_wait_pipe(struct file *filp)
 
 	while (trace_empty(iter)) {
 
+		if (update_last_data_if_empty(iter->tr))
+			return 0;
+
+		/* Readonly instances can never receive new events. */
+		if (trace_array_is_readonly(iter->tr))
+			return 0;
+
 		if ((filp->f_flags & O_NONBLOCK)) {
 			return -EAGAIN;
 		}
@@ -5457,9 +5464,6 @@ tracing_read_pipe(struct file *filp, char __user *ubuf,
 	}
 
 waitagain:
-	if (update_last_data_if_empty(iter->tr))
-		return 0;
-
 	sret = tracing_wait_pipe(filp);
 	if (sret <= 0)
 		return sret;
@@ -7159,6 +7163,9 @@ ssize_t tracing_buffers_read(struct file *filp, char __user *ubuf,
 			if (update_last_data_if_empty(iter->tr))
 				return 0;
 
+			if (trace_array_is_readonly(iter->tr))
+				return 0;
+
 			if ((filp->f_flags & O_NONBLOCK))
 				return -EAGAIN;
 
@@ -7222,6 +7229,7 @@ int tracing_buffers_release(struct inode *inode, struct file *file)
 }
 
 struct buffer_ref {
+	struct file			*file;
 	struct trace_buffer		*buffer;
 	struct buffer_data_read_page	*rpage;
 	int				cpu;
@@ -7233,6 +7241,7 @@ static void buffer_ref_release(struct buffer_ref *ref)
 	if (!refcount_dec_and_test(&ref->refcount))
 		return;
 	ring_buffer_free_read_page(ref->buffer, ref->cpu, ref->rpage);
+	fput(ref->file);
 	kfree(ref);
 }
 
@@ -7351,6 +7360,7 @@ ssize_t tracing_buffers_splice_read(struct file *file, loff_t *ppos,
 			break;
 		}
 
+		ref->file = get_file(file);
 		page = virt_to_page(ring_buffer_read_page_data(ref->rpage));
 
 		spd.pages[i] = page;
@@ -7375,6 +7385,12 @@ ssize_t tracing_buffers_splice_read(struct file *file, loff_t *ppos,
 		if (woken)
 			goto out;
 
+		if (!iter->snapshot && update_last_data_if_empty(iter->tr))
+			
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__find_event_file`
- 外部函数：`__trace_array_get`
- 外部函数：`__trace_early_add_events`
- 外部函数：`alloc_cpumask_var`
- 外部函数：`allocate_trace_buffer`
- 外部函数：`atomic_read_acquire`
- 外部函数：`cancel_work_sync`
- 外部函数：`clear_ftrace_function_probes`
- 外部函数：`container_of`
- 外部函数：`cpumask_copy`
- 外部函数：`create_trace_option_files`
- 外部函数：`d_inode`
- 外部函数：`defined`
- 外部函数：`event_trace_add_tracer`
- 外部函数：`event_trace_del_tracer`
- 外部函数：`flag_changed`
- 外部函数：`flex_array_size`
- 外部函数：`free_cpumask_var`
- 外部函数：`free_percpu`
- 外部函数：`ftrace_allocate_ftrace_ops`
- 外部函数：`ftrace_clear_pids`
- 外部函数：`ftrace_create_function_files`
- 外部函数：`ftrace_destroy_function_files`
- 外部函数：`ftrace_free_ftrace_ops`
- 外部函数：`ftrace_graph_graph_time_control`
- 外部函数：`ftrace_init_trace_array`
- 外部函数：`ftrace_init_tracefs`
- 外部函数：`ftrace_pid_follow_fork`
- 外部函数：`guard`
- 外部函数：`kfree`
- 外部函数：`kfree_const`
- 外部函数：`kfree_rcu`
- 外部函数：`kmalloc_obj`
- 外部函数：`kstrdup`
- 外部函数：`kstrdup_const`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add`
- 外部函数：`list_add_rcu`
- 外部函数：`list_del`
- 外部函数：`list_del_rcu`
- 外部函数：`lockdep_assert_held`
- 外部函数：`memset`
- 外部函数：`module_for_each_mod`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`pr_warn`
- 外部函数：`queue_work`
- 外部函数：`raw_spin_lock_init`
- 外部函数：`refcount_dec_and_test`
- 外部函数：`reserve_mem_release_by_name`
- 外部函数：`reset`
- 外部函数：`ring_buffer_change_overwrite`
- 外部函数：`ring_buffer_empty`
- 外部函数：`ring_buffer_empty_cpu`
- 外部函数：`ring_buffer_free`
- 外部函数：`ring_buffer_free_read_page`
- 外部函数：`ring_buffer_iter_empty`
- 外部函数：`ring_buffer_normalize_time_stamp`
- 外部函数：`ring_buffer_read_page_data`
- 外部函数：`ring_buffer_record_disable`
- 外部函数：`ring_buffer_record_enable`
- 外部函数：`ring_buffer_record_is_set_on`
- 外部函数：`ring_buffer_reset`
- 外部函数：`ring_buffer_time_stamp`
- 外部函数：`snprintf`
- 外部函数：`spin_lock_init`
- 外部函数：`strcmp`
- 外部函数：`strscpy`
- 外部函数：`struct_size`
- 外部函数：`synchronize_rcu`
- 外部函数：`trace_alloc_tgid_map`
- 外部函数：`trace_allocate_snapshot`
- 外部函数：`trace_array_is_readonly`
- 外部函数：`trace_buffer_iter`
- 外部函数：`trace_clock_local`
- 外部函数：`trace_create_maxlat_file`
- 外部函数：`trace_event_enable_cmd_record`
- 外部函数：`trace_event_enable_tgid_record`
- 外部函数：`trace_event_follow_fork`
- 外部函数：`trace_printk_control`
- 外部函数：`trace_printk_start_stop_comm`
- 外部函数：`tracefs_create_dir`
- 外部函数：`tracefs_create_file`
- 外部函数：`tracefs_create_instance_dir`
- 外部函数：`tracefs_remove`
- 外部函数：`tracer_uses_snapshot`
- 外部函数：`tracing_dentry_percpu`
- 外部函数：`tracing_get_cpu`
- 外部函数：`tracing_get_dentry`
- 外部函数：`tracing_wait_pipe`
- 外部函数：`vfree`
- 外部函数：`virt_to_page`
- 外部函数：`work_pending`
- 外部函数：`zalloc_cpumask_var`
- 大写宏：`BLOCK`
- 大写宏：`CONFIG_FUNCTION_GRAPH_TRACER`
- 大写宏：`CONFIG_FUNCTION_PROFILER`
- 大写宏：`CONFIG_MODULES`
- 大写宏：`CONFIG_TRACER_SNAPSHOT`
- 大写宏：`COPY_MARKER`
- 大写宏：`CPU`
- 大写宏：`EAGAIN`
- 大写宏：`EBUSY`
- 大写宏：`EEXIST`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`EOF`
- 大写宏：`EPOLLIN`
- 大写宏：`EPOLLRDNORM`
- 大写宏：`ERR_PTR`
- 大写宏：`EVENT_FORK`
- 大写宏：`EXPORT_SYMBOL_GPL`
- 大写宏：`FPROFILE_DEFAULT_FLAGS`
- 大写宏：`FUNC_FORK`
- 大写宏：`GFP_KERNEL`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IS_ERR`
- 大写宏：`MEM_FAIL`
- 大写宏：`MODULE_NAME_LEN`
- 大写宏：`MOD_TEXT`
- 大写宏：`NULL`
- 大写宏：`OVERWRITE`
- 大写宏：`O_NONBLOCK`
- 大写宏：`PRINTK`
- 大写宏：`PRINTK_MSGONLY`
- 大写宏：`PROF_TEXT_OFFSET`
- 大写宏：`PTR_ERR_OR_ZERO`
- 大写宏：`READ_ONCE`
- 大写宏：`RECORD_CMD`
- 大写宏：`RECORD_TGID`
- 大写宏：`RING_BUFFER_ALL_CPUS`
- 大写宏：`SPLICE_F_NONBLOCK`
- 大写宏：`TRACE_ARRAY_FL_BOOT`
- 大写宏：`TRACE_ARRAY_FL_GLOBAL`
- 大写宏：`TRACE_ARRAY_FL_LAST_BOOT`
- 大写宏：`TRACE_ARRAY_FL_VMALLOC`
- 大写宏：`TRACE_FLAGS_MAX_SIZE`
- 大写宏：`TRACE_GRAPH_GRAPH_TIME`
- 大写宏：`TRACE_ITER`
- 大写宏：`TRACE_MMAP_IOCTL_GET_READER`
- 大写宏：`TRACE_MODE_READ`
- 大写宏：`TRACE_MODE_WRITE`
- 大写宏：`TRACE_PRINTK`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WRITE_ONCE`
- 外部类型：`An`
- 外部类型：`Avoid`
- 外部类型：`But`
- 外部类型：`Could`
- 外部类型：`Disable`
- 外部类型：`Early`
- 外部类型：`Failed`
- 外部类型：`Give`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`Iterators`
- 外部类型：`Make`
- 外部类型：`Making`
- 外部类型：`Must`
- 外部类型：`Need`
- 外部类型：`Only`
- 外部类型：`Options`
- 外部类型：`Read`
- 外部类型：`Reference`
- 外部类型：`Reset`
- 外部类型：`See`
- 外部类型：`Set`
- 外部类型：`Since`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`Using`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Writers`
- 外部类型：`arch_spinlock_t`
- 外部类型：`array_buffer`
- 外部类型：`buffer_data_read_page`
- 外部类型：`dentry`
- 外部类型：`file`
- 外部类型：`file_operations`
- 外部类型：`list_head`
- 外部类型：`module`
- 外部类型：`ring_buffer_iter`
- 外部类型：`trace_array`
- 外部类型：`trace_buffer`
- 外部类型：`trace_iterator`
- 外部类型：`trace_module_delta`
- 外部类型：`tracer`
- 外部类型：`tracer_flags`
- 外部类型：`umode_t`
- 外部类型：`work_struct`
- 外部类型：`workqueue_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-1416a584ab` → 本草稿移入 `cases/defect/auto-linux-1416a584ab/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
