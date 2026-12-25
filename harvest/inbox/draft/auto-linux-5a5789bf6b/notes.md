# auto-linux-5a5789bf6b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#902b6b938e50b59e47d86d701f9ad36f24d57a48](https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 219 |
| 编译错误数（gcc syntax-only） | 26（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #902b6b938e50b59e47d86d701f9ad36f24d57a48 (https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 2938；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 902b6b938e50b59e47d86d701f9ad36f24d57a48 Merge tag 'for-7.5/io_uring-20261221' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -229,7 +229,7 @@ static __cold struct io_ring_ctx *io_ring_ctx_alloc(struct io_uring_params *p)
 	int hash_bits;
 	bool ret;
 
-	ctx = kzalloc_obj(*ctx);
+	ctx = kzalloc_obj(*ctx, GFP_KERNEL_ACCOUNT);
 	if (!ctx)
 		return NULL;
 
@@ -286,6 +286,7 @@ static __cold struct io_ring_ctx *io_ring_ctx_alloc(struct io_uring_params *p)
 	mutex_init(&ctx->tctx_lock);
 	ctx->submit_state.free_list.next = NULL;
 	INIT_HLIST_HEAD(&ctx->waitid_list);
+	INIT_LIST_HEAD(&ctx->waitid_pids);
 	xa_init_flags(&ctx->zcrx_ctxs, XA_FLAGS_ALLOC);
 #ifdef CONFIG_FUTEX
 	INIT_HLIST_HEAD(&ctx->futex_list);
@@ -328,7 +329,7 @@ static void io_clean_op(struct io_kiocb *req)
 		kfree(req->async_data);
 		req->async_data = NULL;
 	}
-	req->flags &= ~IO_REQ_CLEAN_FLAGS;
+	io_req_clear_flags(req, IO_REQ_CLEAN_FLAGS);
 }
 
 /*
@@ -339,7 +340,7 @@ static void io_clean_op(struct io_kiocb *req)
 inline void io_req_track_inflight(struct io_kiocb *req)
 {
 	if (!(req->flags & REQ_F_INFLIGHT)) {
-		req->flags |= REQ_F_INFLIGHT;
+		io_req_set_flags(req, REQ_F_INFLIGHT);
 		atomic_inc(&req->tctx->inflight_tracked);
 	}
 }
@@ -349,8 +350,7 @@ static struct io_kiocb *__io_prep_linked_timeout(struct io_kiocb *req)
 	if (WARN_ON_ONCE(!req->link))
 		return NULL;
 
-	req->flags &= ~REQ_F_ARM_LTIMEOUT;
-	req->flags |= REQ_F_LINK_TIMEOUT;
+	io_req_switch_flags(req, REQ_F_ARM_LTIMEOUT, REQ_F_LINK_TIMEOUT);
 
 	/* linked timeouts should have two refs once prep'ed */
 	io_req_set_refcount(req);
@@ -363,7 +363,7 @@ static void io_prep_async_work(struct io_kiocb *req)
 	const struct io_issue_def *def = &io_issue_defs[req->opcode];
 
 	if (!(req->flags & REQ_F_CREDS)) {
-		req->flags |= REQ_F_CREDS;
+		io_req_set_flags(req, REQ_F_CREDS);
 		req->creds = get_current_cred();
 	}
 
@@ -373,7 +373,7 @@ static void io_prep_async_work(struct io_kiocb *req)
 		atomic_or(IO_WQ_WORK_CONCURRENT, &req->work.flags);
 
 	if (req->file && !(req->flags & REQ_F_FIXED_FILE))
-		req->flags |= io_file_get_flags(req->file);
+		io_req_set_flags(req, io_file_get_flags(req->file));
 
 	if (req->file && (req->flags & REQ_F_ISREG)) {
 		bool should_hash = def->hash_reg_file;
@@ -530,11 +530,11 @@ static __cold noinline bool io_queue_deferred(struct io_ring_ctx *ctx)
 
 void __io_commit_cqring_flush(struct io_ring_ctx *ctx)
 {
-	if (ctx->int_flags & IO_RING_F_POLL_ACTIVATED)
+	if (data_race(ctx->int_flags) & IO_RING_F_POLL_ACTIVATED)
 		io_poll_wq_wake(ctx);
-	if (ctx->int_flags & IO_RING_F_OFF_TIMEOUT_USED)
+	if (data_race(ctx->int_flags) & IO_RING_F_OFF_TIMEOUT_USED)
 		io_flush_timeouts(ctx);
-	if (ctx->int_flags & IO_RING_F_HAS_EVFD)
+	if (data_race(ctx->int_flags) & IO_RING_F_HAS_EVFD)
 		io_eventfd_signal(ctx, true, false);
 }
 
@@ -965,6 +965,9 @@ bool io_req_post_cqe32(struct io_kiocb *req, struct io_uring_cqe cqe[2])
 	struct io_ring_ctx *ctx = req->ctx;
 	bool posted;
 
+	if (!wq_list_empty(&ctx->submit_state.compl_reqs))
+		__io_submit_flush_completions(ctx);
+
 	lockdep_assert(!io_wq_current_is_worker());
 	lockdep_assert_held(&ctx->uring_lock);
 
@@ -1016,7 +1019,7 @@ static void io_req_complete_post(struct io_kiocb *req, unsigned issue_flags)
 	 * the submitter task context, IOPOLL protects with uring_lock. A drain
 	 * request ends the drain under uring_lock as its CQE is posted.
 	 */
-	if ((ctx->int_flags & IO_RING_F_LOCKLESS_CQ) ||
+	if ((data_race(ctx->int_flags) & IO_RING_F_LOCKLESS_CQ) ||
 	    (req->flags & (REQ_F_REISSUE | REQ_F_IO_DRAIN))) {
 defer_complete:
 		req->io_task_work.func = io_req_task_complete;
@@ -1037,7 +1040,7 @@ static void io_req_complete_post(struct io_kiocb *req, unsigned issue_flags)
 	 * which holds a reference. Hence it can't be the last put. The CQE
 	 * has been posted, last put frees it.
 	 */
-	req->flags |= REQ_F_CQE_SKIP;
+	io_req_set_flags(req, REQ_F_CQE_SKIP);
 	req_ref_put(req);
 }
 
@@ -1090,7 +1093,7 @@ __cold bool __io_alloc_req_refill(struct io_ring_ctx *ctx)
 __cold void io_free_req(struct io_kiocb *req)
 {
 	/* refs were already put, restore t
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__io_cqring_events`
- 外部函数：`__io_req_set_refcount`
- 外部函数：`__must_hold`
- 外部函数：`atomic_andnot`
- 外部函数：`atomic_dec`
- 外部函数：`atomic_inc`
- 外部函数：`atomic_or`
- 外部函数：`atomic_read`
- 外部函数：`atomic_set`
- 外部函数：`audit_uring_entry`
- 外部函数：`audit_uring_exit`
- 外部函数：`cleanup`
- 外部函数：`clear_bit`
- 外部函数：`cond_resched`
- 外部函数：`container_of`
- 外部函数：`copy_from_user`
- 外部函数：`current_cred`
- 外部函数：`fail`
- 外部函数：`fget`
- 外部函数：`file_inode`
- 外部函数：`get_current_cred`
- 外部函数：`guard`
- 外部函数：`io_allowed_run_tw`
- 外部函数：`io_cache_free`
- 外部函数：`io_cq_lock`
- 外部函数：`io_cq_unlock_post`
- 外部函数：`io_cqring_events`
- 外部函数：`io_cqring_wait`
- 外部函数：`io_disarm_next`
- 外部函数：`io_do_iopoll`
- 外部函数：`io_eventfd_signal`
- 外部函数：`io_file_can_poll`
- 外部函数：`io_fixup_restart_res`
- 外部函数：`io_flush_timeouts`
- 外部函数：`io_for_each_link`
- 外部函数：`io_free_batch_list`
- 外部函数：`io_get_cqe_overflow`
- 外部函数：`io_kbuf_drop_legacy`
- 外部函数：`io_poll_wq_wake`
- 外部函数：`io_put_file`
- 外部函数：`io_put_kbuf`
- 外部函数：`io_put_rsrc_node`
- 外部函数：`io_queue_linked_timeout`
- 外部函数：`io_queue_sqe`
- 外部函数：`io_req_complete_defer`
- 外部函数：`io_req_complete_ready`
- 外部函数：`io_req_set_refcount`
- 外部函数：`io_req_set_res`
- 外部函数：`io_req_task_work_add`
- 外部函数：`io_ring_submit_lock`
- 外部函数：`io_ring_submit_unlock`
- 外部函数：`io_rsrc_node_lookup`
- 外部函数：`io_run_local_work_locked`
- 外部函数：`io_run_task_work`
- 外部函数：`io_slot_file`
- 外部函数：`io_slot_flags`
- 外部函数：`io_task_work_pending`
- 外部函数：`io_tw_lock`
- 外部函数：`io_wq_current_is_worker`
- 外部函数：`io_wq_enqueue`
- 外部函数：`io_wq_hash_work`
- 外部函数：`io_wq_is_hashed`
- 外部函数：`issue`
- 外部函数：`kfree`
- 外部函数：`kzalloc_obj`
- 外部函数：`likely`
- 外部函数：`list_del`
- 外部函数：`list_empty`
- 外部函数：`list_first_entry`
- 外部函数：`lockdep_assert`
- 外部函数：`lockdep_assert_held`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`mutex_init`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`need_resched`
- 外部函数：`override_creds`
- 外部函数：`percpu_counter_sub`
- 外部函数：`prep`
- 外部函数：`put_cred`
- 外部函数：`put_task_struct`
- 外部函数：`raw_spin_lock_irq`
- 外部函数：`raw_spin_unlock_irq`
- 外部函数：`req_ref_put`
- 外部函数：`req_ref_put_and_test`
- 外部函数：`req_set_fail`
- 外部函数：`request`
- 外部函数：`revert_creds`
- 外部函数：`same_thread_group`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`task_sigpending`
- 外部函数：`task_work_pending`
- 外部函数：`trace_io_uring_file_get`
- 外部函数：`trace_io_uring_queue_async_work`
- 外部函数：`u64_to_user_ptr`
- 外部函数：`unlikely`
- 外部函数：`wake_up`
- 外部函数：`wq_stack_add_head`
- 外部函数：`xa_init_flags`
- 大写宏：`BIT`
- 大写宏：`BUG_ON`
- 大写宏：`BUILD_BUG_ON`
- 大写宏：`CONFIG_FUTEX`
- 大写宏：`CONFIG_KASAN`
- 大写宏：`CQE`
- 大写宏：`EACCES`
- 大写宏：`EBADFD`
- 大写宏：`EBADR`
- 大写宏：`ECANCELED`
- 大写宏：`EEXIST`
- 大写宏：`EFAULT`
- 大写宏：`EINTR`
- 大写宏：`EINVAL`
- 大写宏：`ERESTARTSYS`
- 大写宏：`FMODE_NOWAIT`
- 大写宏：`FOP_DIO_PARALLEL_WRITE`
- 大写宏：`INIT_HLIST_HEAD`
- 大写宏：`IOPOLL`
- 大写宏：`IORING_CQE_F_32`
- 大写宏：`IORING_ENTER_GETEVENTS`
- 大写宏：`IORING_OP_SPLICE`
- 大写宏：`IORING_REG_WAIT_TS`
- 大写宏：`IORING_SETUP_CQE32`
- 大写宏：`IORING_SETUP_DEFER_TASKRUN`
- 大写宏：`IORING_SQ_CQ_OVERFLOW`
- 大写宏：`IOU_COMPLETE`
- 大写宏：`IOU_ISSUE_SKIP_COMPLETE`
- 大写宏：`IO_CHECK_CQ_DROPPED_BIT`
- 大写宏：`IO_CHECK_CQ_OVERFLOW_BIT`
- 大写宏：`IO_RING_F_DRAIN_ACTIVE`
- 大写宏：`IO_RING_F_DRAIN_NEXT`
- 大写宏：`IO_RING_F_HAS_EVFD`
- 大写宏：`IO_RING_F_LOCKLESS_CQ`
- 大写宏：`IO_RING_F_OFF_TIMEOUT_USED`
- 大写宏：`IO_RING_F_POLL_ACTIVATED`
- 大写宏：`IO_RING_F_SYSCALL_IOPOLL`
- 大写宏：`IO_URING_F_COMPLETE_DEFER`
- 大写宏：`IO_URING_F_INLINE`
- 大写宏：`IO_URING_F_IOWQ`
- 大写宏：`IO_URING_F_UNLOCKED`
- 大写宏：`IO_URING_PTR_POISON`
- 大写宏：`IO_WQ_WORK_CANCEL`
- 大写宏：`IO_WQ_WORK_CONCURRENT`
- 大写宏：`IO_WQ_WORK_UNBOUND`
- 大写宏：`IS_ENABLED`
- 大写宏：`LINK`
- 大写宏：`NSEC_PER_USEC`
- 大写宏：`NULL`
- 大写宏：`O_DIRECT`
- 大写宏：`O_NONBLOCK`
- 大写宏：`PF_KTHREAD`
- 大写宏：`READ_ONCE`
- 大写宏：`REQ_F_APOLL_MULTISHOT`
- 大写宏：`REQ_F_ARM_LTIMEOUT`
- 大写宏：`REQ_F_ASYNC_DATA`
- 大写宏：`REQ_F_BUFFER_SELECTED`
- 大写宏：`REQ_F_BUF_NODE`
- 大写宏：`REQ_F_CQE_SKIP`
- 大写宏：`REQ_F_CREDS`
- 大写宏：`REQ_F_FAIL`
- 大写宏：`REQ_F_FIXED_FILE`
- 大写宏：`REQ_F_FORCE_ASYNC`
- 大写宏：`REQ_F_HARDLINK`
- 大写宏：`REQ_F_INFLIGHT`
- 大写宏：`REQ_F_IOPOLL`
- 大写宏：`REQ_F_IO_DRAIN`
- 大写宏：`REQ_F_ISREG`
- 大写宏：`REQ_F_ISREG_BIT`
- 大写宏：`REQ_F_LINK`
- 大写宏：`REQ_F_LINK_TIMEOUT`
- 大写宏：`REQ_F_MULTISHOT`
- 大写宏：`REQ_F_NEED_CLEANUP`
- 大写宏：`REQ_F_POLLED`
- 大写宏：`REQ_F_REFCOUNT`
- 大写宏：`REQ_F_REISSUE`
- 大写宏：`REQ_F_SQE_COPIED`
- 大写宏：`REQ_F_SUPPORT_NOWAIT`
- 大写宏：`REQ_F_SUPPORT_NOWAIT_BIT`
- 大写宏：`S_ISBLK`
- 大写宏：`S_ISREG`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`XA_FLAGS_ALLOC`
- 外部类型：`CQEs`
- 外部类型：`Don`
- 外部类型：`Drop`
- 外部类型：`Extra`
- 外部类型：`For`
- 外部类型：`Hence`
- 外部类型：`Ideally`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`In`
- 外部类型：`It`
- 外部类型：`Not`
- 外部类型：`Nothing`
- 外部类型：`Only`
- 外部类型：`Otherwise`
- 外部类型：`Similarly`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`We`
- 外部类型：`async_poll`
- 外部类型：`cred`
- 外部类型：`ext_arg`
- 外部类型：`file`
- 外部类型：`io_cold_def`
- 外部类型：`io_issue_def`
- 外部类型：`io_kiocb`
- 外部类型：`io_overflow_cqe`
- 外部类型：`io_req_flags_t`
- 外部类型：`io_ring_ctx`
- 外部类型：`io_rsrc_node`
- 外部类型：`io_tw_req`
- 外部类型：`io_tw_token_t`
- 外部类型：`io_uring_cqe`
- 外部类型：`io_uring_getevents_arg`
- 外部类型：`io_uring_task`
- 外部类型：`io_wq_work_node`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5a5789bf6b` → 本草稿移入 `cases/defect/auto-linux-5a5789bf6b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
