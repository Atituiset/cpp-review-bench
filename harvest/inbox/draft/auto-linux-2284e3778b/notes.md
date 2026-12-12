# auto-linux-2284e3778b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#b2b9d9a90507470ef5de629a96f9ec625c7c606a](https://github.com/torvalds/linux/commit/b2b9d9a90507470ef5de629a96f9ec625c7c606a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 129 |
| 编译错误数（gcc syntax-only） | 268（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b2b9d9a90507470ef5de629a96f9ec625c7c606a (https://github.com/torvalds/linux/commit/b2b9d9a90507470ef5de629a96f9ec625c7c606a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 5590；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b2b9d9a90507470ef5de629a96f9ec625c7c606a Merge tag 'perf-urgent-2026-12-12' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -334,6 +334,7 @@ static void event_function_call(struct perf_event *event, event_f func, void *da
 		.func = func,
 		.data = data,
 	};
+	int ret;
 
 	if (!event->parent) {
 		/*
@@ -353,28 +354,31 @@ static void event_function_call(struct perf_event *event, event_f func, void *da
 		return;
 
 again:
-	if (!task_function_call(task, event_function, &efs))
-		return;
+	scoped_guard (irq) {
+		cpuctx = this_cpu_ptr(&perf_cpu_context);
+		guard(perf_ctx_lock)(cpuctx, ctx);
+		/*
+		 * Reload the task pointer, it might have been changed by
+		 * a concurrent perf_event_context_sched_out().
+		 */
+		task = ctx->task;
+		if (task == TASK_TOMBSTONE)
+			return;
+		if (ctx->is_active) {
+			/*
+			 * event_function() will double-check/validate
+			 * the task <-> ctx relation.
+			 */
+			get_task_struct(task);
+			break;
+		}
+		return func(event, NULL, ctx, data);
+	}
 
-	local_irq_disable();
-	cpuctx = this_cpu_ptr(&perf_cpu_context);
-	perf_ctx_lock(cpuctx, ctx);
-	/*
-	 * Reload the task pointer, it might have been changed by
-	 * a concurrent perf_event_context_sched_out().
-	 */
-	task = ctx->task;
-	if (task == TASK_TOMBSTONE)
-		goto unlock;
-	if (ctx->is_active) {
-		perf_ctx_unlock(cpuctx, ctx);
-		local_irq_enable();
+	ret = task_function_call(task, event_function, &efs);
+	put_task_struct(task);
+	if (ret)
 		goto again;
-	}
-	func(event, NULL, ctx, data);
-unlock:
-	perf_ctx_unlock(cpuctx, ctx);
-	local_irq_enable();
 }
 
 /*
@@ -807,20 +811,28 @@ do {									\
 	___p;								\
 })
 
-static bool perf_skip_pmu_ctx(struct perf_event_pmu_context *pmu_ctx,
-			      enum event_type_t event_type)
+static inline bool perf_skip_pmu_ctx(struct perf_event_context *ctx,
+				     struct perf_event_pmu_context *pmu_ctx,
+				     enum event_type_t event_type)
 {
+	if (ctx->disabled) {
+		WARN_ON_ONCE((ctx->disabled & EVENT_FLAGS) != (event_type & EVENT_FLAGS));
+		return !pmu_ctx->disabled;
+	}
+
 	if ((event_type & EVENT_CGROUP) && !pmu_ctx->nr_cgroups)
 		return true;
+
 	if ((event_type & EVENT_GUEST) &&
 	    !(pmu_ctx->pmu->capabilities & PERF_PMU_CAP_MEDIATED_VPMU))
 		return true;
+
 	return false;
 }
 
 #define for_each_epc(_epc, _ctx, _pmu, _event_type)			\
 	list_for_each_entry(_epc, &((_ctx)->pmu_ctx_list), pmu_ctx_entry) \
-		if (perf_skip_pmu_ctx(_epc, _event_type))		\
+		if (perf_skip_pmu_ctx(_ctx, _epc, _event_type))		\
 			continue;					\
 		else if (_pmu && _epc->pmu != _pmu)			\
 			continue;					\
@@ -831,17 +843,28 @@ static void perf_ctx_disable(struct perf_event_context *ctx,
 {
 	struct perf_event_pmu_context *pmu_ctx;
 
-	for_each_epc(pmu_ctx, ctx, NULL, event_type)
+	WARN_ON_ONCE(ctx->disabled);
+
+	for_each_epc(pmu_ctx, ctx, NULL, event_type) {
+		WARN_ON_ONCE(pmu_ctx->disabled);
+		pmu_ctx->disabled = 1;
 		perf_pmu_disable(pmu_ctx->pmu);
+	}
+
+	ctx->disabled = EVENT_ALL | (event_type & EVENT_FLAGS);
 }
 
 static void perf_ctx_enable(struct perf_event_context *ctx,
 			    enum event_type_t event_type)
 {
 	struct perf_event_pmu_context *pmu_ctx;
 
-	for_each_epc(pmu_ctx, ctx, NULL, event_type)
+	for_each_epc(pmu_ctx, ctx, NULL, event_type) {
+		pmu_ctx->disabled = 0;
 		perf_pmu_enable(pmu_ctx->pmu);
+	}
+
+	ctx->disabled = 0;
 }
 
 static void ctx_sched_out(struct perf_event_context *ctx, struct pmu *pmu, enum event_type_t event_type);
@@ -5587,7 +5610,17 @@ detach_task_ctx_data(struct task_struct *p)
 
 	scoped_guard (rcu) {
 		cd = rcu_dereference(p->perf_ctx_data);
-		if (!cd || !refcount_dec_and_test(&cd->refcount))
+		if (!cd)
+			return;
+
+		/*
+		 * When called from perf_event_exit_task(); the refcount is
+		 * immaterial; simply free the cd.
+		 */
+		if (p == current && p->flags & PF_EXITING)
+			break;
+
+		if (!refcount_dec_and_test(&cd->refcount))
 			return;
 	}
 
@@ -6181,14 +6214,14 @@ static int __perf_read_group_add(struct perf_event *leader,
 	if (read_format & PERF_FORMAT_ID)
 		values[n++] = primary_event_id(leader);
 	if (read_format & PERF_FORMAT_LOST)
-		values[n++] = ato
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__load_acquire`
- 外部函数：`__perf_event_header_size`
- 外部函数：`__perf_event_read_size`
- 外部函数：`__perf_remove_from_context`
- 外部函数：`__store_release`
- 外部函数：`__this_cpu_read`
- 外部函数：`_perf_event_enable`
- 外部函数：`active`
- 外部函数：`atomic64_read`
- 外部函数：`barrier`
- 外部函数：`cond_resched`
- 外部函数：`container_of`
- 外部函数：`ctx_flexible_sched_in`
- 外部函数：`ctx_resched`
- 外部函数：`del`
- 外部函数：`event_function_call`
- 外部函数：`for_each_epc`
- 外部函数：`func`
- 外部函数：`get_event_groups`
- 外部函数：`is_cgroup_event`
- 外部函数：`is_software_event`
- 外部函数：`likely`
- 外部函数：`list_add_tail`
- 外部函数：`list_del_init`
- 外部函数：`local64_read`
- 外部函数：`local_clock`
- 外部函数：`local_irq_disable`
- 外部函数：`local_irq_enable`
- 外部函数：`lockdep_assert_held`
- 外部函数：`lockdep_assert_irqs_disabled`
- 外部函数：`min`
- 外部函数：`only`
- 外部函数：`perf_data_size`
- 外部函数：`perf_event_context_sched_out`
- 外部函数：`perf_event_groups_insert`
- 外部函数：`perf_event_time_now`
- 外部函数：`perf_event_update_sibling_time`
- 外部函数：`perf_event_update_time`
- 外部函数：`pinned`
- 外部函数：`pmu_disable`
- 外部函数：`pmu_enable`
- 外部函数：`raw_spin_lock`
- 外部函数：`raw_spin_unlock`
- 外部函数：`rcu_dereference`
- 外部函数：`refcount_dec_and_test`
- 外部函数：`s`
- 外部函数：`siblings`
- 外部函数：`smp_call_function_single`
- 外部函数：`smp_processor_id`
- 外部函数：`such`
- 外部函数：`task_cpu`
- 外部函数：`this_cpu_ptr`
- 大写宏：`ALL`
- 大写宏：`CPU`
- 大写宏：`EAGAIN`
- 大写宏：`EINVAL`
- 大写宏：`ERROR`
- 大写宏：`ESRCH`
- 大写宏：`EVENT_ALL`
- 大写宏：`EVENT_CGROUP`
- 大写宏：`EVENT_CPU`
- 大写宏：`EVENT_FLAGS`
- 大写宏：`EVENT_FLEXIBLE`
- 大写宏：`EVENT_FROZEN`
- 大写宏：`EVENT_GUEST`
- 大写宏：`EVENT_PINNED`
- 大写宏：`EVENT_TIME`
- 大写宏：`EVENT_TIME_FROZEN`
- 大写宏：`FROZEN`
- 大写宏：`IPI`
- 大写宏：`IRQ`
- 大写宏：`MEDIATED_VPMU`
- 大写宏：`NMI`
- 大写宏：`NULL`
- 大写宏：`PAGE_SHIFT`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PERF_ATTACH_CONTEXT`
- 大写宏：`PERF_EVENT_STATE_ACTIVE`
- 大写宏：`PERF_EVENT_STATE_ERROR`
- 大写宏：`PERF_EVENT_STATE_INACTIVE`
- 大写宏：`PERF_EVENT_STATE_OFF`
- 大写宏：`PERF_EV_CAP_SIBLING`
- 大写宏：`PERF_FORMAT_ID`
- 大写宏：`PERF_FORMAT_LOST`
- 大写宏：`PERF_PMU_CAP_MEDIATED_VPMU`
- 大写宏：`PMU`
- 大写宏：`TIME`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WRITE_ONCE`
- 大写宏：`XXX`
- 外部类型：`Also`
- 外部类型：`Always`
- 外部类型：`Among`
- 外部类型：`And`
- 外部类型：`Asymmetry`
- 外部类型：`Because`
- 外部类型：`Events`
- 外部类型：`For`
- 外部类型：`Guest`
- 外部类型：`IRQs`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Inherit`
- 外部类型：`No`
- 外部类型：`Now`
- 外部类型：`Otherwise`
- 外部类型：`PMUs`
- 外部类型：`Reload`
- 外部类型：`Schedule`
- 外部类型：`See`
- 外部类型：`Since`
- 外部类型：`The`
- 外部类型：`To`
- 外部类型：`We`
- 外部类型：`cgroup_subsys_state`
- 外部类型：`event_type_t`
- 外部类型：`list_head`
- 外部类型：`perf_cgroup`
- 外部类型：`perf_cgroup_info`
- 外部类型：`perf_cpu_context`
- 外部类型：`perf_cpu_pmu_context`
- 外部类型：`perf_event`
- 外部类型：`perf_event_attr`
- 外部类型：`perf_event_context`
- 外部类型：`perf_event_groups`
- 外部类型：`perf_event_pmu_context`
- 外部类型：`perf_event_state`
- 外部类型：`perf_time_ctx`
- 外部类型：`pmu`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-2284e3778b` → 本草稿移入 `cases/defect/auto-linux-2284e3778b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
