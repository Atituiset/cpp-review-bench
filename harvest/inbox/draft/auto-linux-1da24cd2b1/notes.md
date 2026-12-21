# auto-linux-1da24cd2b1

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
| 外部依赖数（dep_count） | 90 |
| 编译错误数（gcc syntax-only） | 104（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #867fe7f38a8b726af643a4b48757ac7cf39457a4 (https://github.com/torvalds/linux/commit/867fe7f38a8b726af643a4b48757ac7cf39457a4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 801；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 867fe7f38a8b726af643a4b48757ac7cf39457a4 Merge tag 'vfs-7.5-rc1.writeback' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -614,6 +614,12 @@ static void cgwb_release_workfn(struct work_struct *work)
 						release_work);
 	struct backing_dev_info *bdi = wb->bdi;
 
+	scoped_guard(spinlock_irq, &cgwb_lock) {
+		/* a newer wb may have taken the slot, see cgwb_create() */
+		radix_tree_delete_item(&bdi->cgwb_tree, wb->memcg_css->id, wb);
+		list_del(&wb->offline_node);
+	}
+
 	mutex_lock(&wb->bdi->cgwb_release_mutex);
 	wb_shutdown(wb);
 
@@ -627,29 +633,71 @@ static void cgwb_release_workfn(struct work_struct *work)
 
 	fprop_local_destroy_percpu(&wb->memcg_completions);
 
-	spin_lock_irq(&cgwb_lock);
-	list_del(&wb->offline_node);
-	spin_unlock_irq(&cgwb_lock);
-
 	wb_exit(wb);
 	bdi_put(bdi);
 	WARN_ON_ONCE(!list_empty(&wb->b_attached));
 	WARN_ON_ONCE(work_pending(&wb->switch_work));
+	WARN_ON_ONCE(work_pending(&wb->replaced_work));
 	call_rcu(&wb->rcu, cgwb_free_rcu);
 }
 
+static void cgwb_replaced_workfn(struct work_struct *work)
+{
+	struct bdi_writeback *wb = container_of(work, struct bdi_writeback,
+						replaced_work);
+
+	do {
+		cond_resched_tasks_rcu_qs();
+	} while (switch_replaced_cgwb(wb));
+	wb_put(wb);
+}
+
+static void cgwb_queue_replaced_work(struct bdi_writeback *wb)
+{
+	lockdep_assert_held(&cgwb_lock);
+
+	if (wb_tryget(wb) && !queue_work(system_dfl_wq, &wb->replaced_work))
+		wb_put(wb);
+}
+
+/**
+ * cgwb_kick_replaced - queue @wb's replaced_work if @wb has been replaced
+ * @wb: wb that inodes were just switched to
+ *
+ * An inode switch pins its target wb before the switch lands, and the wb
+ * may be replaced in cgwb_create() and have its replaced_work run in
+ * between.  Kick the work again so that those inodes reach the successor
+ * too.  A dying wb that still owns its slot is left alone: foreign flushes
+ * can reach it, and the work would look up @wb itself.
+ */
+void cgwb_kick_replaced(struct bdi_writeback *wb)
+{
+	if (!wb_dying(wb))
+		return;
+
+	spin_lock_irq(&cgwb_lock);
+	if (radix_tree_lookup(&wb->bdi->cgwb_tree, wb->memcg_css->id) != wb)
+		cgwb_queue_replaced_work(wb);
+	spin_unlock_irq(&cgwb_lock);
+}
+
 static void cgwb_release(struct percpu_ref *refcnt)
 {
 	struct bdi_writeback *wb = container_of(refcnt, struct bdi_writeback,
 						refcnt);
 	queue_work(cgwb_release_wq, &wb->release_work);
 }
 
+/*
+ * A killed wb stays in bdi->cgwb_tree until it is released or replaced in
+ * cgwb_create(), so that foreign flushes can still find it through
+ * wb_get_lookup().  Inodes attached to it can keep collecting dirty pages
+ * from other memcgs until they are written back and switched away.
+ */
 static void cgwb_kill(struct bdi_writeback *wb)
 {
 	lockdep_assert_held(&cgwb_lock);
 
-	WARN_ON(!radix_tree_delete(&wb->bdi->cgwb_tree, wb->memcg_css->id));
 	list_del(&wb->memcg_node);
 	list_del(&wb->blkcg_node);
 	list_add(&wb->offline_node, &offline_cgwbs);
@@ -669,7 +717,8 @@ static int cgwb_create(struct backing_dev_info *bdi,
 	struct mem_cgroup *memcg;
 	struct cgroup_subsys_state *blkcg_css;
 	struct list_head *memcg_cgwb_list, *blkcg_cgwb_list;
-	struct bdi_writeback *wb;
+	struct bdi_writeback *wb, *old_wb;
+	void __rcu **slot;
 	unsigned long flags;
 	int ret = 0;
 
@@ -681,6 +730,8 @@ static int cgwb_create(struct backing_dev_info *bdi,
 	/* look up again under lock and discard on blkcg mismatch */
 	spin_lock_irqsave(&cgwb_lock, flags);
 	wb = radix_tree_lookup(&bdi->cgwb_tree, memcg_css->id);
+	if (wb && wb_dying(wb))
+		wb = NULL;
 	if (wb && wb->blkcg_css != blkcg_css) {
 		cgwb_kill(wb);
 		wb = NULL;
@@ -714,6 +765,7 @@ static int cgwb_create(struct backing_dev_info *bdi,
 	INIT_WORK(&wb->switch_work, inode_switch_wbs_work_fn);
 	init_llist_head(&wb->switch_wbs_ctxs);
 	INIT_WORK(&wb->release_work, cgwb_release_workfn);
+	INIT_WORK(&wb->replaced_work, cgwb_replaced_workfn);
 	set_bit(WB_registered, &wb->state);
 	bdi_get(bdi);
 
@@ -727,8 +779,28 @@ static int cgwb_create(struct backing_dev_info *bdi,
 	spin_lock_irqsave(&cgwb_lock, flags);
 	if (test_bit(WB_registered, &bdi->wb.state) &&
 	
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atomic_set`
- 外部函数：`bdi_get`
- 外部函数：`blkcg_get_cgwb_list`
- 外部函数：`blkcg_pin_online`
- 外部函数：`blkcg_unpin_online`
- 外部函数：`call_rcu`
- 外部函数：`cgroup_get_e_css`
- 外部函数：`container_of`
- 外部函数：`css_get`
- 外部函数：`css_put`
- 外部函数：`delayed_work_pending`
- 外部函数：`flush_delayed_work`
- 外部函数：`fprop_local_destroy_percpu`
- 外部函数：`fprop_local_init_percpu`
- 外部函数：`init_llist_head`
- 外部函数：`kfree`
- 外部函数：`kmalloc_obj`
- 外部函数：`kref_put`
- 外部函数：`list_add`
- 外部函数：`list_add_tail_rcu`
- 外部函数：`list_del`
- 外部函数：`list_del_rcu`
- 外部函数：`list_empty`
- 外部函数：`lockdep_assert_held`
- 外部函数：`mem_cgroup_from_css`
- 外部函数：`memset`
- 外部函数：`might_alloc`
- 外部函数：`mod_delayed_work`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`percpu_counter_destroy_many`
- 外部函数：`percpu_counter_init_many`
- 外部函数：`percpu_ref_exit`
- 外部函数：`percpu_ref_init`
- 外部函数：`queue_work`
- 外部函数：`radix_tree_delete`
- 外部函数：`radix_tree_for_each_slot`
- 外部函数：`radix_tree_insert`
- 外部函数：`radix_tree_lookup`
- 外部函数：`rcu_read_lock`
- 外部函数：`set_bit`
- 外部函数：`specific`
- 外部函数：`spin_lock_init`
- 外部函数：`spin_lock_irq`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irq`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`test_and_clear_bit`
- 外部函数：`test_bit`
- 外部函数：`to_delayed_work`
- 外部函数：`unlikely`
- 外部函数：`wb_blkcg_offline`
- 外部函数：`wb_get_create`
- 外部函数：`wb_get_lookup`
- 外部函数：`wb_memcg_offline`
- 外部函数：`wb_tryget`
- 外部函数：`wb_update_bandwidth`
- 外部函数：`wb_workfn`
- 外部函数：`work_pending`
- 大写宏：`EEXIST`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`INIT_DELAYED_WORK`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`INIT_WORK`
- 大写宏：`IOW`
- 大写宏：`MB_TO_PAGES`
- 大写宏：`NR_WB_STAT_ITEMS`
- 大写宏：`NULL`
- 大写宏：`WARN_ON`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`As`
- 外部类型：`Don`
- 外部类型：`Drain`
- 外部类型：`If`
- 外部类型：`Make`
- 外部类型：`On`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`WB_registered`
- 外部类型：`backing_dev_info`
- 外部类型：`bdi_writeback`
- 外部类型：`cgroup_subsys_state`
- 外部类型：`gfp_t`
- 外部类型：`kref`
- 外部类型：`list_head`
- 外部类型：`mem_cgroup`
- 外部类型：`percpu_ref`
- 外部类型：`rcu_head`
- 外部类型：`work_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-1da24cd2b1` → 本草稿移入 `cases/defect/auto-linux-1da24cd2b1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
