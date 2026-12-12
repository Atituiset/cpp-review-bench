# auto-linux-40a2439e2d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#368c8aaaef5e76664339c54d364cd65e0a1970b0](https://github.com/torvalds/linux/commit/368c8aaaef5e76664339c54d364cd65e0a1970b0) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 198 |
| 编译错误数（gcc syntax-only） | 493（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #368c8aaaef5e76664339c54d364cd65e0a1970b0 (https://github.com/torvalds/linux/commit/368c8aaaef5e76664339c54d364cd65e0a1970b0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 15283；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 368c8aaaef5e76664339c54d364cd65e0a1970b0 Merge tag 'sched-urgent-2026-12-12' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -8073,7 +8073,7 @@ static int choose_idle_cpu(int cpu, struct task_struct *p)
 }
 
 static void
-requeue_delayed_entity(struct cfs_rq *cfs_rq, struct sched_entity *se)
+requeue_delayed_task(struct cfs_rq *cfs_rq, struct sched_entity *se)
 {
 	/*
 	 * se->sched_delayed should imply: se->on_rq == 1.
@@ -8093,7 +8093,7 @@ requeue_delayed_entity(struct cfs_rq *cfs_rq, struct sched_entity *se)
 		cfs_rq->h_nr_queued++;
 	}
 
-	update_load_avg(cfs_rq, se, 0);
+	update_load_avg(cfs_rq_of(se), se, 0);
 	clear_delayed(se);
 }
 
@@ -8105,7 +8105,7 @@ static unsigned long enqueue_hierarchy(struct task_struct *p, int flags)
 	int h_nr_runnable = 1;
 
 	/*
-	 * Accounted via requeue_delayed_entity() calling
+	 * Accounted via requeue_delayed_task() calling
 	 * clear_delayed() when delayed task wakes up.
 	 */
 	if (se->sched_delayed)
@@ -8178,7 +8178,7 @@ enqueue_task_fair(struct rq *rq, struct task_struct *p, int flags)
 	update_curr_eevdf(cfs_rq);
 
 	if (flags & ENQUEUE_DELAYED) {
-		requeue_delayed_entity(cfs_rq, se);
+		requeue_delayed_task(cfs_rq, se);
 		return;
 	}
 
@@ -12937,8 +12937,9 @@ static void update_idle_cpu_scan(struct lb_env *env,
 	y = SCHED_CAPACITY_SCALE - tmp;
 
 	/* equation [2] */
-	y *= llc_weight;
+	y *= max(llc_weight, 32);
 	do_div(y, SCHED_CAPACITY_SCALE);
+	y = min_t(u64, y, llc_weight);
 	if ((int)y != sd_share->nr_idle_scan)
 		WRITE_ONCE(sd_share->nr_idle_scan, (int)y);
 }
@@ -15271,32 +15272,23 @@ static inline void task_tick_core(struct rq *rq, struct task_struct *curr)
  */
 
 /*
- * se_fi_update - Update the cfs_rq->zero_vruntime_fi in a CFS hierarchy if needed.
+ * cfs_rq_fi_update - Update the cfs_rq->zero_vruntime_fi in a CFS hierarchy if needed.
  */
-static void se_fi_update(const struct sched_entity *se, unsigned int fi_seq,
-			 bool forceidle)
+static void cfs_rq_fi_update(struct cfs_rq *cfs_rq, unsigned int fi_seq, bool forceidle)
 {
-	for_each_sched_entity(se) {
-		struct cfs_rq *cfs_rq = cfs_rq_of(se);
-
-		if (forceidle) {
-			if (cfs_rq->forceidle_seq == fi_seq)
-				break;
-			cfs_rq->forceidle_seq = fi_seq;
-		}
+	if (forceidle && cfs_rq->forceidle_seq == fi_seq)
+		return;
 
-		cfs_rq->zero_vruntime_fi = cfs_rq->zero_vruntime;
-	}
+	cfs_rq->forceidle_seq = fi_seq;
+	cfs_rq->zero_vruntime_fi = cfs_rq->zero_vruntime;
 }
 
 void task_vruntime_update(struct rq *rq, struct task_struct *p, bool in_fi)
 {
-	struct sched_entity *se = &p->se;
-
 	if (p->sched_class != &fair_sched_class)
 		return;
 
-	se_fi_update(se, rq->core->core_forceidle_seq, in_fi);
+	cfs_rq_fi_update(&rq->cfs, rq->core->core_forceidle_seq, in_fi);
 }
 
 bool cfs_prio_less(const struct task_struct *a, const struct task_struct *b,
@@ -15314,10 +15306,13 @@ bool cfs_prio_less(const struct task_struct *a, const struct task_struct *b,
 	cfs_rqa = &task_rq(a)->cfs;
 	cfs_rqb = &task_rq(b)->cfs;
 
+	cfs_rq_fi_update(cfs_rqa, rq->core->core_forceidle_seq, in_fi);
+	cfs_rq_fi_update(cfs_rqb, rq->core->core_forceidle_seq, in_fi);
+
 	/*
 	 * Find delta after normalizing se's vruntime with its cfs_rq's
 	 * zero_vruntime_fi, which would have been updated in prior calls
-	 * to se_fi_update().
+	 * to cfs_rq_fi_update().
 	 */
 	delta = vruntime_op(sea->vruntime, "-", seb->vruntime) +
 		vruntime_op(cfs_rqb->zero_vruntime_fi, "-", cfs_rqa->zero_vruntime_fi);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__BUILD_BUG_vruntime_cmp`
- 外部函数：`__BUILD_BUG_vruntime_op`
- 外部函数：`___update_load_avg`
- 外部函数：`__assign_cfs_rq_runtime`
- 外部函数：`__builtin_strcmp`
- 外部函数：`__schedstat_set`
- 外部函数：`__schedstats_from_se`
- 外部函数：`__shr_u64`
- 外部函数：`__signed_scalar_typeof`
- 外部函数：`__update_load_avg_cfs_rq`
- 外部函数：`__update_load_avg_se`
- 外部函数：`__update_sa`
- 外部函数：`abs`
- 外部函数：`account_group_exec_runtime`
- 外部函数：`add_positive`
- 外部函数：`arch_scale_freq_capacity`
- 外部函数：`atomic_long_add`
- 外部函数：`cfs_rq_clock_pelt`
- 外部函数：`cfs_rq_of`
- 外部函数：`cgroup_account_cputime`
- 外部函数：`class`
- 外部函数：`cpu_active`
- 外部函数：`cpu_of`
- 外部函数：`cpu_rq`
- 外部函数：`cpu_to_node`
- 外部函数：`cpu_util_cfs`
- 外部函数：`cpufreq_update_util`
- 外部函数：`delayed`
- 外部函数：`dequeue_entity`
- 外部函数：`div64_long`
- 外部函数：`div_u64`
- 外部函数：`dl_server_update`
- 外部函数：`do_div`
- 外部函数：`enqueue_entity`
- 外部函数：`enqueue_load_avg`
- 外部函数：`entity_is_task`
- 外部函数：`ewma`
- 外部函数：`fits_llc_nr`
- 外部函数：`fls`
- 外部函数：`get_nr_threads`
- 外部函数：`get_pelt_divider`
- 外部函数：`get_sched_cache_scale`
- 外部函数：`group_cfs_rq`
- 外部函数：`guard`
- 外部函数：`invariant`
- 外部函数：`likely`
- 外部函数：`list_add_tail_rcu`
- 外部函数：`llc_id`
- 外部函数：`lockdep_assert_held`
- 外部函数：`max`
- 外部函数：`max_t`
- 外部函数：`migrate_task_rq_fair`
- 外部函数：`min`
- 外部函数：`min_t`
- 外部函数：`mul_u32_u32`
- 外部函数：`mul_u64_u32_shr`
- 外部函数：`per_cpu`
- 外部函数：`per_cpu_ptr`
- 外部函数：`pref_llc_running_dec`
- 外部函数：`quota`
- 外部函数：`raw_spin_lock`
- 外部函数：`raw_spin_unlock`
- 外部函数：`rcu_dereference_all`
- 外部函数：`rcu_dereference_sched_domain`
- 外部函数：`resched_curr_lazy`
- 外部函数：`rq_clock`
- 外部函数：`rq_clock_task`
- 外部函数：`rq_of`
- 外部函数：`run`
- 外部函数：`scale_load_down`
- 外部函数：`sched_cache_enabled`
- 外部函数：`sched_cache_fork`
- 外部函数：`sched_cfs_bandwidth_slice`
- 外部函数：`sched_feat`
- 外部函数：`sched_setnuma`
- 外部函数：`schedstat_enabled`
- 外部函数：`se_weight`
- 外部函数：`set_delayed`
- 外部函数：`should`
- 外部函数：`static_branch_likely`
- 外部函数：`static_key_false`
- 外部函数：`swap`
- 外部函数：`task_cpu`
- 外部函数：`task_llc`
- 外部函数：`task_of`
- 外部函数：`task_on_rq_queued`
- 外部函数：`task_rq`
- 外部函数：`task_throttle_setup_work`
- 外部函数：`task_tick_cache`
- 外部函数：`task_util`
- 外部函数：`tg_cfs_bandwidth`
- 外部函数：`trace_pelt_cfs_tp`
- 外部函数：`trace_pelt_se_tp`
- 外部函数：`trace_sched_stat_runtime`
- 外部函数：`trace_sched_util_est_se_tp`
- 外部函数：`typeof`
- 外部函数：`u64_u32_store_copy`
- 外部函数：`unlikely`
- 外部函数：`update_curr_eevdf`
- 外部函数：`user_mode_thread`
- 外部函数：`vruntime_cmp`
- 外部函数：`vruntime_op`
- 外部函数：`w_i`
- 外部函数：`walk_tg_tree_from`
- 外部函数：`zero`
- 大写宏：`BITS_PER_LONG`
- 大写宏：`CFS`
- 大写宏：`CMP_STR`
- 大写宏：`CONFIG_64BIT`
- 大写宏：`CONFIG_NUMA_BALANCING`
- 大写宏：`CPU`
- 大写宏：`EEVDF`
- 大写宏：`ENQUEUE_DELAYED`
- 大写宏：`EWMA`
- 大写宏：`INT_MAX`
- 大写宏：`IOW`
- 大写宏：`LLC`
- 大写宏：`LOAD_AVG_MAX`
- 大写宏：`NICE_0_LOAD`
- 大写宏：`NSEC_PER_MSEC`
- 大写宏：`NULL`
- 大写宏：`NUMA`
- 大写宏：`OP_STR`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PELT`
- 大写宏：`PELT_MIN_DIVIDER`
- 大写宏：`PF_KTHREAD`
- 大写宏：`RDT`
- 大写宏：`READ_ONCE`
- 大写宏：`SCHED_CAPACITY_SCALE`
- 大写宏：`SCHED_CAPACITY_SHIFT`
- 大写宏：`TBD`
- 大写宏：`UTIL_AVG_UNCHANGED`
- 大写宏：`UTIL_EST`
- 大写宏：`UTIL_EST_WEIGHT_SHIFT`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WMULT_CONST`
- 大写宏：`WRITE_ONCE`
- 大写宏：`XXX`
- 外部类型：`Accounted`
- 外部类型：`Add`
- 外部类型：`After`
- 外部类型：`As`
- 外部类型：`But`
- 外部类型：`CPUx`
- 外部类型：`Check`
- 外部类型：`Don`
- 外部类型：`Estimate`
- 外部类型：`Exponential`
- 外部类型：`Fair`
- 外部类型：`Find`
- 外部类型：`For`
- 外部类型：`Get`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`It`
- 外部类型：`Limit`
- 外部类型：`Moving`
- 外部类型：`Nasty`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Nothing`
- 外部类型：`On`
- 外部类型：`Only`
- 外部类型：`Re`
- 外部类型：`Record`
- 外部类型：`Reflects`
- 外部类型：`Request`
- 外部类型：`Rescale`
- 外部类型：`Reset`
- 外部类型：`Scale`
- 外部类型：`See`
- 外部类型：`Set`
- 外部类型：`Skip`
- 外部类型：`Skipped`
- 外部类型：`Suppose`
- 外部类型：`Task`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`Therefore`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Track`
- 外部类型：`Unknown`
- 外部类型：`Update`
- 外部类型：`Use`
- 外部类型：`We`
- 外部类型：`Weighted`
- 外部类型：`When`
- 外部类型：`Where`
- 外部类型：`cfs_bandwidth`
- 外部类型：`cfs_rq`
- 外部类型：`load_weight`
- 外部类型：`rq`
- 外部类型：`sched_avg`
- 外部类型：`sched_cache_group`
- 外部类型：`sched_cache_time`
- 外部类型：`sched_domain`
- 外部类型：`sched_entity`
- 外部类型：`sched_statistics`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-40a2439e2d` → 本草稿移入 `cases/defect/auto-linux-40a2439e2d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
