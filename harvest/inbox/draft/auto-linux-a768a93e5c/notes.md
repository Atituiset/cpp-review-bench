# auto-linux-a768a93e5c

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
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 82（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #902b6b938e50b59e47d86d701f9ad36f24d57a48 (https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 265；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 902b6b938e50b59e47d86d701f9ad36f24d57a48 Merge tag 'for-7.5/io_uring-20261221' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -247,7 +247,7 @@ int io_async_cancel(struct io_kiocb *req, unsigned int issue_flags)
 	if (cd.flags & IORING_ASYNC_CANCEL_FD) {
 		if (req->flags & REQ_F_FIXED_FILE ||
 		    cd.flags & IORING_ASYNC_CANCEL_FD_FIXED) {
-			req->flags |= REQ_F_FIXED_FILE;
+			io_req_set_flags(req, REQ_F_FIXED_FILE);
 			req->file = io_file_get_fixed(req, cancel->fd,
 							issue_flags);
 		} else {
@@ -262,8 +262,6 @@ int io_async_cancel(struct io_kiocb *req, unsigned int issue_flags)
 
 	ret = __io_async_cancel(&cd, tctx, issue_flags);
 done:
-	if (ret < 0)
-		req_set_fail(req);
 	io_req_set_res(req, ret, 0);
 	return IOU_COMPLETE;
 }
@@ -621,6 +619,9 @@ static s64 tctx_inflight_exit(struct io_uring_task *tctx)
 
 	inflight = tctx_inflight(tctx, false);
 	xa_for_each(&tctx->xa, index, node) {
+		/* the sqpoll thread cancels its own requests */
+		if (node->ctx->sq_data)
+			continue;
 		/* unlocked read is fine, the caller re-evaluates until done */
 		inflight -= data_race(node->ctx->nr_notifs);
 		/* takes ->uring_lock, we hold nothing on the group exit path */
@@ -667,6 +668,12 @@ __cold void io_uring_cancel_generic(bool cancel_all, struct io_sq_data *sqd)
 	 * thread.
 	 */
 	group_exit = !cancel_all && io_task_group_exiting();
+	/*
+	 * Let io-wq finish bounded work first, like regular file writes that
+	 * are queued. It's gone before anything it may arm gets canceled.
+	 */
+	if (group_exit && tctx->io_wq)
+		io_wq_exit_workers(tctx->io_wq);
 	if (cancel_all)
 		flags = IO_CANCEL_ALL;
 	else if (group_exit)
@@ -680,12 +687,11 @@ __cold void io_uring_cancel_generic(bool cancel_all, struct io_sq_data *sqd)
 		unsigned int state;
 
 		io_uring_drop_tctx_refs(current);
+		/* read completions before checking for them, and cancelations */
+		inflight = tctx_inflight(tctx, false);
 		if (io_tctx_cancel_done(tctx, cancel_all, group_exit))
 			break;
 
-		/* read completions before cancelations */
-		inflight = tctx_inflight(tctx, false);
-
 		if (!sqd) {
 			xa_for_each(&tctx->xa, index, node) {
 				/* sqpoll task will cancel all its requests */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__set_current_state`
- 外部函数：`atomic_read`
- 外部函数：`container_of`
- 外部函数：`data_race`
- 外部函数：`io_cancel_match_sequence`
- 外部函数：`io_file_get_fixed`
- 外部函数：`io_futex_cancel`
- 外部函数：`io_poll_cancel`
- 外部函数：`io_req_set_res`
- 外部函数：`io_ring_submit_lock`
- 外部函数：`io_ring_submit_unlock`
- 外部函数：`io_timeout_cancel`
- 外部函数：`io_timeouts_armed`
- 外部函数：`io_uring_drop_tctx_refs`
- 外部函数：`io_waitid_cancel`
- 外部函数：`io_wq_cancel_cb`
- 外部函数：`io_wq_current_is_worker`
- 外部函数：`max`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`percpu_counter_sum`
- 外部函数：`req_set_fail`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 大写宏：`EALREADY`
- 大写宏：`ENOENT`
- 大写宏：`IORING_ASYNC_CANCEL_ALL`
- 大写宏：`IORING_ASYNC_CANCEL_ANY`
- 大写宏：`IORING_ASYNC_CANCEL_FD`
- 大写宏：`IORING_ASYNC_CANCEL_FD_FIXED`
- 大写宏：`IORING_ASYNC_CANCEL_OP`
- 大写宏：`IORING_ASYNC_CANCEL_USERDATA`
- 大写宏：`IOU_COMPLETE`
- 大写宏：`IO_CANCEL_ALL`
- 大写宏：`IO_WQ_CANCEL_NOTFOUND`
- 大写宏：`IO_WQ_CANCEL_OK`
- 大写宏：`IO_WQ_CANCEL_RUNNING`
- 大写宏：`REQ_F_FIXED_FILE`
- 大写宏：`SIGNAL_GROUP_EXIT`
- 大写宏：`TASK_RUNNING`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`Don`
- 外部类型：`Fall`
- 外部类型：`Pending`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`Work`
- 外部类型：`io_cancel_data`
- 外部类型：`io_kiocb`
- 外部类型：`io_ring_ctx`
- 外部类型：`io_tctx_node`
- 外部类型：`io_uring_task`
- 外部类型：`io_wq_cancel`
- 外部类型：`io_wq_work`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-a768a93e5c` → 本草稿移入 `cases/defect/auto-linux-a768a93e5c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
