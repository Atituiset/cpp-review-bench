# auto-linux-9d82ed0a13

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#ae0542ad5667fc4714d3ccb02556e741411656e1](https://github.com/torvalds/linux/commit/ae0542ad5667fc4714d3ccb02556e741411656e1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 141 |
| 编译错误数（gcc syntax-only） | 319（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ae0542ad5667fc4714d3ccb02556e741411656e1 (https://github.com/torvalds/linux/commit/ae0542ad5667fc4714d3ccb02556e741411656e1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2146；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ae0542ad5667fc4714d3ccb02556e741411656e1 Merge tag 'drm-xe-fixes-2026-12-17' of https://gitlab.freedesktop.org/drm/xe/kernel into drm-fixes :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2116,6 +2116,12 @@ static const struct xe_sched_backend_ops xe_sched_ops = {
 	.process_msg = guc_exec_queue_process_msg,
 };
 
+static long guc_exec_queue_job_timeout(struct xe_exec_queue *q)
+{
+	return (q->vm && xe_vm_in_lr_mode(q->vm)) ? MAX_SCHEDULE_TIMEOUT :
+		msecs_to_jiffies(q->sched_props.job_timeout_ms);
+}
+
 static int guc_exec_queue_init(struct xe_exec_queue *q)
 {
 	struct xe_gpu_scheduler *sched;
@@ -2143,8 +2149,7 @@ static int guc_exec_queue_init(struct xe_exec_queue *q)
 	for (i = 0; i < MAX_STATIC_MSG_TYPE; ++i)
 		INIT_LIST_HEAD(&ge->static_msgs[i].link);
 
-	timeout = (q->vm && xe_vm_in_lr_mode(q->vm)) ? MAX_SCHEDULE_TIMEOUT :
-		  msecs_to_jiffies(q->sched_props.job_timeout_ms);
+	timeout = guc_exec_queue_job_timeout(q);
 
 	err = alloc_guc_id(guc, q);
 	if (err)
@@ -3112,6 +3117,9 @@ static void guc_exec_queue_start(struct xe_exec_queue *q)
 						     xe_lrc_ring_head(q->lrc[i]));
 			}
 		}
+		/* Only kernel queues survive a TDR with a zeroed timeout */
+		if (q->flags & EXEC_QUEUE_FLAG_KERNEL)
+			sched->base.timeout = guc_exec_queue_job_timeout(q);
 		xe_sched_resubmit_jobs(sched);
 	}
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__guc_exec_queue_policy_add_execution_quantum`
- 外部函数：`__guc_exec_queue_policy_add_preemption_timeout`
- 外部函数：`__guc_exec_queue_policy_add_priority`
- 外部函数：`__guc_exec_queue_policy_add_slpc_exec_queue_freq_req`
- 外部函数：`atomic_and`
- 外部函数：`atomic_or`
- 外部函数：`atomic_read`
- 外部函数：`cancel_delayed_work_sync`
- 外部函数：`clear_exec_queue_pending_disable`
- 外部函数：`clear_exec_queue_pending_enable`
- 外部函数：`clear_exec_queue_pending_resume`
- 外部函数：`container_of`
- 外部函数：`deregister_exec_queue`
- 外部函数：`drm_dev_enter`
- 外部函数：`drm_dev_exit`
- 外部函数：`drm_dev_get`
- 外部函数：`drm_dev_put`
- 外部函数：`guc_exec_queue_fini`
- 外部函数：`guc_to_gt`
- 外部函数：`guc_to_xe`
- 外部函数：`kfree`
- 外部函数：`ktime_get`
- 外部函数：`ktime_ms_delta`
- 外部函数：`list_for_each_entry`
- 外部函数：`lower_32_bits`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`smp_rmb`
- 外部函数：`smp_wmb`
- 外部函数：`stopped`
- 外部函数：`trace_xe_exec_queue_cleanup_entity`
- 外部函数：`trace_xe_exec_queue_destroy`
- 外部函数：`trace_xe_exec_queue_scheduling_disable`
- 外部函数：`trace_xe_exec_queue_scheduling_done`
- 外部函数：`trace_xe_exec_queue_scheduling_enable`
- 外部函数：`trace_xe_sched_msg_recv`
- 外部函数：`wait_event`
- 外部函数：`wait_event_timeout`
- 外部函数：`wake_up`
- 外部函数：`wake_up_all`
- 外部函数：`xa_erase`
- 外部函数：`xa_insert`
- 外部函数：`xe_assert`
- 外部函数：`xe_destroy_wq_queue`
- 外部函数：`xe_exec_queue_fini`
- 外部函数：`xe_exec_queue_is_multi_queue`
- 外部函数：`xe_exec_queue_is_multi_queue_secondary`
- 外部函数：`xe_exec_queue_multi_queue_primary`
- 外部函数：`xe_gt_assert`
- 外部函数：`xe_gt_recovery_pending`
- 外部函数：`xe_gt_reset_async`
- 外部函数：`xe_gt_warn`
- 外部函数：`xe_guc_ct_send`
- 外部函数：`xe_guc_exec_queue_trigger_cleanup`
- 外部函数：`xe_guc_id_mgr_release_locked`
- 外部函数：`xe_guc_id_mgr_reserve_locked`
- 外部函数：`xe_lrc_descriptor`
- 外部函数：`xe_lrc_ring_head`
- 外部函数：`xe_lrc_set_multi_queue_priority`
- 外部函数：`xe_map_wr`
- 外部函数：`xe_pm_runtime_put`
- 外部函数：`xe_sched_msg_lock`
- 外部函数：`xe_sched_msg_unlock`
- 外部函数：`xe_sched_resubmit_jobs`
- 外部函数：`xe_sched_submission_start`
- 外部函数：`xe_sched_tdr_queue_imm`
- 外部函数：`xe_sleep_relaxed_ms`
- 外部函数：`xe_uc_fw_is_running`
- 外部函数：`xe_vm_in_lr_mode`
- 大写宏：`ARRAY_SIZE`
- 大写宏：`BIT`
- 大写宏：`CGP`
- 大写宏：`CGP_SYNC`
- 大写宏：`CGP_SYNC_DONE`
- 大写宏：`CGP_VERSION_MAJOR_SHIFT`
- 大写宏：`DISABLE`
- 大写宏：`ENABLE`
- 大写宏：`EXEC_QUEUE_FLAG_LOW_LATENCY`
- 大写宏：`G2H`
- 大写宏：`G2H_LEN_DW_DEREGISTER_CONTEXT`
- 大写宏：`G2H_LEN_DW_MULTI_QUEUE_CONTEXT`
- 大写宏：`G2H_LEN_DW_SCHED_CONTEXT_MODE_SET`
- 大写宏：`GFP_KERNEL`
- 大写宏：`GPU`
- 大写宏：`GUC_CONTEXT_`
- 大写宏：`H2G`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`INIT_WORK`
- 大写宏：`IS_SRIOV_VF`
- 大写宏：`MAX_SCHEDULE_TIMEOUT`
- 大写宏：`MAX_STATIC_MSG_TYPE`
- 大写宏：`NULL`
- 大写宏：`READ_ONCE`
- 大写宏：`SCHED_DONE`
- 大写宏：`SLPC_CTX_FREQ_REQ_IS_COMPUTE`
- 大写宏：`TDR`
- 大写宏：`WRITE_ONCE`
- 大写宏：`XE_GUC_ACTION_HOST2GUC_UPDATE_CONTEXT_POLICIES`
- 大写宏：`XE_GUC_ACTION_MULTI_QUEUE_CONTEXT_CGP_SYNC`
- 大写宏：`XE_GUC_ACTION_SCHED_CONTEXT_MODE_SET`
- 大写宏：`XE_WARN_ON`
- 外部类型：`As`
- 外部类型：`Ban`
- 外部类型：`Confirm`
- 外部类型：`Currently`
- 外部类型：`Expected`
- 外部类型：`Flag`
- 外部类型：`Group`
- 外部类型：`GuC`
- 外部类型：`Hence`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Keep`
- 外部类型：`Make`
- 外部类型：`Non`
- 外部类型：`Pending`
- 外部类型：`Record`
- 外部类型：`Replay`
- 外部类型：`Reserve`
- 外部类型：`Reset`
- 外部类型：`Schedule`
- 外部类型：`Take`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Unknown`
- 外部类型：`VFs`
- 外部类型：`Wait`
- 外部类型：`Wake`
- 外部类型：`We`
- 外部类型：`drm_device`
- 外部类型：`guc_update_exec_queue_policy`
- 外部类型：`size_t`
- 外部类型：`work_struct`
- 外部类型：`xe_device`
- 外部类型：`xe_exec_queue`
- 外部类型：`xe_exec_queue_group`
- 外部类型：`xe_exec_queue_priority`
- 外部类型：`xe_gpu_scheduler`
- 外部类型：`xe_guc`
- 外部类型：`xe_guc_exec_queue`
- 外部类型：`xe_multi_queue_priority`
- 外部类型：`xe_sched_msg`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-9d82ed0a13` → 本草稿移入 `cases/defect/auto-linux-9d82ed0a13/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
