# auto-linux-255547b9d6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#b6c2dc95a2ed30750f209c734a808d68353dab72](https://github.com/torvalds/linux/commit/b6c2dc95a2ed30750f209c734a808d68353dab72) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 254 |
| 编译错误数（gcc syntax-only） | 430（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b6c2dc95a2ed30750f209c734a808d68353dab72 (https://github.com/torvalds/linux/commit/b6c2dc95a2ed30750f209c734a808d68353dab72)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 5400；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b6c2dc95a2ed30750f209c734a808d68353dab72 Merge tag 'perf-urgent-2026-12-19' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5397,7 +5397,8 @@ static bool is_sb_event(struct perf_event *event)
 	    attr->comm || attr->comm_exec ||
 	    attr->task || attr->ksymbol ||
 	    attr->context_switch || attr->text_poke ||
-	    attr->bpf_event || attr->defer_output)
+	    attr->bpf_event || attr->defer_output ||
+	    attr->namespaces || attr->cgroup)
 		return true;
 
 	return false;
@@ -8546,11 +8547,16 @@ void perf_output_sample(struct perf_output_handle *handle,
 				perf_output_copy(handle, data->br_stack_cntr, size);
 			}
 		} else {
+			u64 nr = 0;
+			u64 hw_idx = -1ULL;
+
 			/*
 			 * we always store at least the value of nr
 			 */
-			u64 nr = 0;
 			perf_output_put(handle, nr);
+
+			if (branch_sample_hw_index(event))
+				perf_output_put(handle, hw_idx);
 		}
 	}
 
@@ -8884,6 +8890,8 @@ void perf_prepare_sample(struct perf_sample_data *data,
 	if (filtered_sample_type & PERF_SAMPLE_BRANCH_STACK) {
 		data->br_stack = NULL;
 		data->dyn_size += sizeof(u64);
+		if (branch_sample_hw_index(event))
+			data->dyn_size += sizeof(u64);
 		data->sample_flags |= PERF_SAMPLE_BRANCH_STACK;
 	}
 
@@ -15311,7 +15319,7 @@ static int perf_event_init_context(struct task_struct *child, u64 clone_flags)
 		ret = inherit_task_group(event, parent, parent_ctx,
 					 child, clone_flags, &inherited_all);
 		if (ret)
-			goto out_unlock;
+			break;
 	}
 
 	raw_spin_lock_irqsave(&parent_ctx->lock, flags);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__free`
- 外部函数：`__perf_event_output`
- 外部函数：`__perf_pending_disable`
- 外部函数：`__perf_pmu_install_event`
- 外部函数：`account_freq_event`
- 外部函数：`account_pmu_sb_event`
- 外部函数：`add_event_to_groups`
- 外部函数：`atomic64_inc_return`
- 外部函数：`atomic_dec_unless_positive`
- 外部函数：`atomic_inc`
- 外部函数：`atomic_inc_not_zero`
- 外部函数：`atomic_inc_unless_negative`
- 外部函数：`atomic_long_cmpxchg`
- 外部函数：`atomic_long_inc_not_zero`
- 外部函数：`atomic_long_set`
- 外部函数：`atomic_read`
- 外部函数：`atomic_set`
- 外部函数：`attach_global_ctx_data`
- 外部函数：`attach_task_ctx_data`
- 外部函数：`aux_output_match`
- 外部函数：`barrier`
- 外部函数：`bpf_prog_inc`
- 外部函数：`call_rcu`
- 外部函数：`container_of`
- 外部函数：`cpu_to_node`
- 外部函数：`css_put`
- 外部函数：`css_tryget_online_from_dir`
- 外部函数：`destroy`
- 外部函数：`detach_perf_ctx_data`
- 外部函数：`event_function`
- 外部函数：`events`
- 外部函数：`exclusive_event_destroy`
- 外部函数：`fd_empty`
- 外部函数：`fd_file`
- 外部函数：`for_each_sibling_event`
- 外部函数：`func`
- 外部函数：`get_callchain_buffers`
- 外部函数：`get_pid_ns`
- 外部函数：`get_task_struct`
- 外部函数：`guard`
- 外部函数：`has_addr_filter`
- 外部函数：`has_aux`
- 外部函数：`has_branch_stack`
- 外部函数：`hw_config`
- 外部函数：`idr_find`
- 外部函数：`init_irq_work`
- 外部函数：`init_task_work`
- 外部函数：`init_waitqueue_head`
- 外部函数：`irq_work_sync`
- 外部函数：`is_cgroup_event`
- 外部函数：`is_exclusive_pmu`
- 外部函数：`is_include_guest_event`
- 外部函数：`is_write_backward`
- 外部函数：`kfree`
- 外部函数：`kmem_cache_alloc_node`
- 外部函数：`kzalloc_obj`
- 外部函数：`kzalloc_objs`
- 外部函数：`list_add`
- 外部函数：`list_add_rcu`
- 外部函数：`list_add_tail`
- 外部函数：`list_del`
- 外部函数：`local64_set`
- 外部函数：`local_dec`
- 外部函数：`local_inc`
- 外部函数：`lockdep_assert_held`
- 外部函数：`lockdep_is_held`
- 外部函数：`mediated_pmu_unaccount_event`
- 外部函数：`memcpy`
- 外部函数：`module_put`
- 外部函数：`movement`
- 外部函数：`mutex_init`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`per_cpu_ptr`
- 外部函数：`perf_cgroup_ensure_storage`
- 外部函数：`perf_cgroup_event_enable`
- 外部函数：`perf_detach_cgroup`
- 外部函数：`perf_event_addr_filters`
- 外部函数：`perf_event_context_sched_out`
- 外部函数：`perf_event_free_bpf_prog`
- 外部函数：`perf_event_free_task`
- 外部函数：`perf_event_init_task`
- 外部函数：`perf_event_open`
- 外部函数：`perf_event_release_kernel`
- 外部函数：`perf_event_time`
- 外部函数：`perf_event_validate_size`
- 外部函数：`perf_event_wakeup`
- 外部函数：`perf_free_addr_filters`
- 外部函数：`perf_group_detach`
- 外部函数：`perf_mmap_close`
- 外部函数：`perf_output_copy`
- 外部函数：`perf_output_put`
- 外部函数：`perf_output_read`
- 外部函数：`perf_pmu_free`
- 外部函数：`perf_pmu_migrate_context`
- 外部函数：`perf_pmu_unregister`
- 外部函数：`perf_put_aux_event`
- 外部函数：`perf_sigtrap`
- 外部函数：`perf_swevent_get_recursion_context`
- 外部函数：`perf_swevent_put_recursion_context`
- 外部函数：`perf_try_init_event`
- 外部函数：`put_callchain_buffers`
- 外部函数：`put_ctx`
- 外部函数：`put_event`
- 外部函数：`put_pmu_ctx`
- 外部函数：`put_task_struct`
- 外部函数：`raw_spin_lock_init`
- 外部函数：`raw_spin_lock_irq`
- 外部函数：`raw_spin_lock_irqsave`
- 外部函数：`raw_spin_unlock_irq`
- 外部函数：`raw_spin_unlock_irqrestore`
- 外部函数：`refcount_inc`
- 外部函数：`refcount_set`
- 外部函数：`return_ptr`
- 外部函数：`ring_buffer_attach`
- 外部函数：`ring_buffer_put`
- 外部函数：`security_perf_event_alloc`
- 外部函数：`security_perf_event_free`
- 外部函数：`static_branch_enable`
- 外部函数：`sync_sched`
- 外部函数：`synchronize_rcu`
- 外部函数：`task_active_pid_ns`
- 外部函数：`this_cpu_ptr`
- 外部函数：`unaccount_event`
- 外部函数：`uprobe_perf_close`
- 外部函数：`wake_up_var`
- 大写宏：`CLASS`
- 大写宏：`CLONE_CLEAR_SIGHAND`
- 大写宏：`CLONE_THREAD`
- 大写宏：`CONFIG_BPF_SYSCALL`
- 大写宏：`CONFIG_EVENT_TRACING`
- 大写宏：`CPU`
- 大写宏：`EBADF`
- 大写宏：`EBUSY`
- 大写宏：`EINVAL`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`EOPNOTSUPP`
- 大写宏：`ERR_CAST`
- 大写宏：`ERR_PTR`
- 大写宏：`GFP_KERNEL`
- 大写宏：`INIT_HLIST_NODE`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IRQ_WORK_INIT_HARD`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`PERF_ATTACH_CALLCHAIN`
- 大写宏：`PERF_ATTACH_CHILD`
- 大写宏：`PERF_ATTACH_CONTEXT`
- 大写宏：`PERF_ATTACH_EXCLUSIVE`
- 大写宏：`PERF_ATTACH_GLOBAL_DATA`
- 大写宏：`PERF_ATTACH_GROUP`
- 大写宏：`PERF_ATTACH_SCHED_CB`
- 大写宏：`PERF_ATTACH_TASK`
- 大写宏：`PERF_ATTACH_TASK_DATA`
- 大写宏：`PERF_EVENT_FLAG_USER_READ_CNT`
- 大写宏：`PERF_EVENT_STATE_DEAD`
- 大写宏：`PERF_EVENT_STATE_INACTIVE`
- 大写宏：`PERF_EVENT_STATE_OFF`
- 大写宏：`PERF_EVENT_STATE_REVOKED`
- 大写宏：`PERF_FORMAT_GROUP`
- 大写宏：`PERF_FORMAT_ID`
- 大写宏：`PERF_FORMAT_LOST`
- 大写宏：`PERF_FORMAT_TOTAL_TIME_ENABLED`
- 大写宏：`PERF_FORMAT_TOTAL_TIME_RUNNING`
- 大写宏：`PERF_HW_EVENT_MASK`
- 大写宏：`PERF_PMU_CAP_AUX_OUTPUT`
- 大写宏：`PERF_PMU_CAP_AUX_PAUSE`
- 大写宏：`PERF_PMU_CAP_EXTENDED_HW_TYPE`
- 大写宏：`PERF_PMU_TYPE_SHIFT`
- 大写宏：`PERF_SAMPLE_ADDR`
- 大写宏：`PERF_SAMPLE_BRANCH_STACK`
- 大写宏：`PERF_SAMPLE_CALLCHAIN`
- 大写宏：`PERF_SAMPLE_CGROUP`
- 大写宏：`PERF_SAMPLE_CODE_PAGE_SIZE`
- 大写宏：`PERF_SAMPLE_CPU`
- 大写宏：`PERF_SAMPLE_DATA_PAGE_SIZE`
- 大写宏：`PERF_SAMPLE_DATA_SRC`
- 大写宏：`PERF_SAMPLE_ID`
- 大写宏：`PERF_SAMPLE_IDENTIFIER`
- 大写宏：`PERF_SAMPLE_IP`
- 大写宏：`PERF_SAMPLE_PERIOD`
- 大写宏：`PERF_SAMPLE_PHYS_ADDR`
- 大写宏：`PERF_SAMPLE_READ`
- 大写宏：`PERF_SAMPLE_STREAM_ID`
- 大写宏：`PERF_SAMPLE_TID`
- 大写宏：`PERF_SAMPLE_TIME`
- 大写宏：`PERF_SAMPLE_TRANSACTION`
- 大写宏：`PERF_SAMPLE_WEIGHT_TYPE`
- 大写宏：`PERF_TYPE_HARDWARE`
- 大写宏：`PERF_TYPE_HW_CACHE`
- 大写宏：`PERF_TYPE_RAW`
- 大写宏：`PMU`
- 大写宏：`PTR_ERR`
- 大写宏：`RB_CLEAR_NODE`
- 大写宏：`RB_ROOT`
- 大写宏：`SRCU`
- 大写宏：`TASK_TOMBSTONE`
- 大写宏：`WARN`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`XXX`
- 外部类型：`As`
- 外部类型：`CPUs`
- 外部类型：`Can`
- 外部类型：`Clone`
- 外部类型：`Disallow`
- 外部类型：`Do`
- 外部类型：`Event`
- 外部类型：`First`
- 外部类型：`Guarantee`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Instead`
- 外部类型：`Link`
- 外部类型：`Make`
- 外部类型：`Must`
- 外部类型：`Negative`
- 外部类型：`Now`
- 外部类型：`One`
- 外部类型：`Otherwise`
- 外部类型：`Our`
- 外部类型：`Precalculate`
- 外部类型：`Prevent`
- 外部类型：`Reload`
- 外部类型：`Requires`
- 外部类型：`Save`
- 外部类型：`See`
- 外部类型：`Similarly`
- 外部类型：`Since`
- 外部类型：`Single`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`bpf_prog`
- 外部类型：`callback_head`
- 外部类型：`cgroup_subsys_state`
- 外部类型：`hw_perf_event`
- 外部类型：`irq_work`
- 外部类型：`kmem_cache`
- 外部类型：`perf_addr_filter_range`
- 外部类型：`perf_addr_filters_head`
- 外部类型：`perf_cgroup`
- 外部类型：`perf_cpu_pmu_context`
- 外部类型：`perf_event`
- 外部类型：`perf_event_attr`
- 外部类型：`perf_event_context`
- 外部类型：`perf_event_groups`
- 外部类型：`perf_event_pmu_context`
- 外部类型：`perf_event_state`
- 外部类型：`perf_overflow_handler_t`
- 外部类型：`perf_sample_data`
- 外部类型：`pmu`
- 外部类型：`pt_regs`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-255547b9d6` → 本草稿移入 `cases/defect/auto-linux-255547b9d6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
