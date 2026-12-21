# auto-linux-d3874fad3d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#867fe7f38a8b726af643a4b48757ac7cf39457a4](https://github.com/torvalds/linux/commit/867fe7f38a8b726af643a4b48757ac7cf39457a4) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 230 |
| 编译错误数（gcc syntax-only） | 75（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #867fe7f38a8b726af643a4b48757ac7cf39457a4 (https://github.com/torvalds/linux/commit/867fe7f38a8b726af643a4b48757ac7cf39457a4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 205；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 867fe7f38a8b726af643a4b48757ac7cf39457a4 Merge tag 'vfs-7.5-rc1.writeback' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -196,35 +196,49 @@ static void wb_queue_work(struct bdi_writeback *wb,
 	spin_unlock_irq(&wb->work_lock);
 }
 
-static bool wb_wait_for_completion_cb(struct wb_completion *done)
+static bool wb_wait_for_completion_cb(struct wb_completion *done,
+				      struct backing_dev_info *bdi)
 {
 	unsigned long timeout = sysctl_hung_task_timeout_secs;
 	unsigned long waited_secs = (jiffies - done->wait_start) / HZ;
+	int left = atomic_read(&done->cnt);
 
 	done->progress_stamp = jiffies;
-	if (timeout && (waited_secs > timeout))
+	if (left && timeout && (waited_secs > timeout))
 		pr_info("INFO: The task %s:%d has been waiting for writeback "
-			"completion for more than %lu seconds.",
-			current->comm, current->pid, waited_secs);
+			"completion for more than %lu seconds (bdi %s, work items left: %d).\n",
+			current->comm, current->pid, waited_secs,
+			bdi_dev_name(bdi), left);
 
-	return !atomic_read(&done->cnt);
+	return !left;
 }
 
 /**
  * wb_wait_for_completion - wait for completion of bdi_writeback_works
  * @done: target wb_completion
+ * @bdi: bdi work items were issued to, NULL for the memcg foreign flushes
  *
  * Wait for one or more work items issued to @bdi with their ->done field
  * set to @done, which should have been initialized with
  * DEFINE_WB_COMPLETION().  This function returns after all such work items
  * are completed.  Work items which are waited upon aren't freed
  * automatically on completion.
  */
-void wb_wait_for_completion(struct wb_completion *done)
+void wb_wait_for_completion(struct wb_completion *done,
+			    struct backing_dev_info *bdi)
 {
+	unsigned long timeout, waited;
+
 	done->wait_start = jiffies;
 	atomic_dec(&done->cnt);		/* put down the initial count */
-	wait_event(*done->waitq, wb_wait_for_completion_cb(done));
+	wait_event(*done->waitq, wb_wait_for_completion_cb(done, bdi));
+
+	timeout = sysctl_hung_task_timeout_secs;
+	waited = jiffies - done->wait_start;
+	if (timeout && waited > timeout * HZ)
+		pr_info("The task %s:%d waited %lu seconds for writeback completion on bdi %s\n",
+			current->comm, current->pid, waited / HZ,
+			bdi_dev_name(bdi));
 }
 
 #ifdef CONFIG_CGROUP_WRITEBACK
@@ -623,6 +637,8 @@ void inode_switch_wbs_work_fn(struct work_struct *work)
 
 	llist_for_each_entry_safe(isw, next_isw, list, list)
 		process_inode_switch_wbs(new_wb, isw);
+	/* @new_wb may have been replaced while the switches were queued */
+	cgwb_kick_replaced(new_wb);
 	wb_put(new_wb);
 	bdi_put(bdi);
 }
@@ -832,6 +848,71 @@ bool cleanup_offline_cgwb(struct bdi_writeback *wb)
 	return restart;
 }
 
+/**
+ * switch_replaced_cgwb - switch a replaced wb's inodes to its successor
+ * @wb: target wb, replaced in bdi->cgwb_tree by another wb of its memcg
+ *
+ * Switch all inodes on @wb's lists, dirty or not, to the wb that foreign
+ * flushes now find for @wb's memcg.  If that one is already gone, fall back
+ * like cleanup_offline_cgwb() does, to the nearest live ancestor's wb or the
+ * root wb.  The switch carries the dirty and writeback page counts, so
+ * nothing needs to be written back first.  Returns %true if not all inodes
+ * were switched and the function has to be restarted.
+ */
+bool switch_replaced_cgwb(struct bdi_writeback *wb)
+{
+	struct cgroup_subsys_state *memcg_css;
+	struct inode_switch_wbs_context *isw;
+	struct bdi_writeback *new_wb;
+	bool restart;
+	int nr = 0;
+
+	new_wb = wb_get_lookup(wb->bdi, wb->memcg_css);
+	for (memcg_css = wb->memcg_css->parent; !new_wb && memcg_css;
+	     memcg_css = memcg_css->parent)
+		new_wb = wb_get_create(wb->bdi, memcg_css, GFP_KERNEL);
+	if (!new_wb)
+		new_wb = &wb->bdi->wb; /* wb_get() is noop for bdi's wb */
+	if (WARN_ON_ONCE(new_wb == wb)) {
+		wb_put(new_wb);
+		return false;
+	}
+
+	isw = kzalloc_flex(*isw, inodes, WB_MAX_INODES_PER_ISW);
+	if (!isw) {
+		wb_put(new_wb);
+		return false;
+	}
+
+	atomic_inc(&isw_nr_in_flight);
+
+	/*
+	 * The scan reorders @wb's lists.  Keep it out of a sync's way, which
+	 * could otherwise mi
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert_spin_locked`
- 外部函数：`atomic_dec`
- 外部函数：`atomic_dec_and_test`
- 外部函数：`atomic_inc`
- 外部函数：`atomic_long_add`
- 外部函数：`atomic_long_sub_return`
- 外部函数：`atomic_read`
- 外部函数：`clear_bit`
- 外部函数：`down_write`
- 外部函数：`inode_do_switch_wbs`
- 外部函数：`inode_state_clear`
- 外部函数：`inode_state_read`
- 外部函数：`kfree`
- 外部函数：`list_add_tail`
- 外部函数：`list_del_init`
- 外部函数：`list_empty`
- 外部函数：`list_move`
- 外部函数：`mod_delayed_work`
- 外部函数：`pr_info`
- 外部函数：`set_bit`
- 外部函数：`spin_lock_irq`
- 外部函数：`spin_unlock_irq`
- 外部函数：`sync`
- 外部函数：`test_bit`
- 外部函数：`trace_writeback_queue`
- 外部函数：`up_write`
- 外部函数：`wait_event`
- 外部函数：`wake_up_all`
- 外部函数：`wb_has_dirty_io`
- 大写宏：`CONFIG_CGROUP_WRITEBACK`
- 大写宏：`DEFINE_WB_COMPLETION`
- 大写宏：`INFO`
- 大写宏：`I_FREEING`
- 大写宏：`I_SYNC_QUEUED`
- 大写宏：`NULL`
- 大写宏：`RCU`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WB_SYNC_ALL`
- 外部类型：`List`
- 外部类型：`Multiple`
- 外部类型：`Otherwise`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`WB_has_dirty_io`
- 外部类型：`WB_registered`
- 外部类型：`Wait`
- 外部类型：`Work`
- 外部类型：`backing_dev_info`
- 外部类型：`bdi_writeback`
- 外部类型：`inode`
- 外部类型：`list_head`
- 外部类型：`llist_node`
- 外部类型：`super_block`
- 外部类型：`wait_queue_head_t`
- 外部类型：`wb_completion`
- 外部类型：`wb_reason`
- 外部类型：`writeback_sync_modes`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-d3874fad3d` → 本草稿移入 `cases/defect/auto-linux-d3874fad3d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
