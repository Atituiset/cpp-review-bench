# auto-linux-cd1dd113eb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#902b6b938e50b59e47d86d701f9ad36f24d57a48](https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 115 |
| 编译错误数（gcc syntax-only） | 84（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #902b6b938e50b59e47d86d701f9ad36f24d57a48 (https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 817；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 902b6b938e50b59e47d86d701f9ad36f24d57a48 Merge tag 'for-7.5/io_uring-20261221' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -473,6 +473,7 @@ struct io_ring_ctx {
 	struct list_head	cq_overflow_list;
 
 	struct hlist_head	waitid_list;
+	struct list_head	waitid_pids;
 
 #ifdef CONFIG_FUTEX
 	struct hlist_head	futex_list;
@@ -546,6 +547,7 @@ struct io_ring_ctx {
 	ktime_t			napi_busy_poll_dt;
 	bool			napi_prefer_busy_poll;
 	u8			napi_track_mode;
+	u16			napi_busy_poll_budget;
 
 	DECLARE_HASHTABLE(napi_ht, 4);
 #endif
@@ -788,6 +790,7 @@ struct io_kiocb {
 	 * For the latter, it points to the selected buffer ID.
 	 */
 	u16				buf_index;
+	bool				cancel_seq_set;
 
 	/* REQ_F_* flags */
 	io_req_flags_t			flags;
@@ -814,7 +817,7 @@ struct io_kiocb {
 	struct io_rsrc_node		*file_node;
 
 	atomic_t			refs;
-	bool				cancel_seq_set;
+	atomic_t			poll_refs;
 
 	union {
 		struct io_task_work	io_task_work;
@@ -838,7 +841,6 @@ struct io_kiocb {
 	/* opcode allocated if it needs to store data for async defer */
 	void				*async_data;
 	/* linked requests, IFF REQ_F_HARDLINK or REQ_F_LINK are set */
-	atomic_t			poll_refs;
 	struct io_kiocb			*link;
 	/* custom credentials, valid IFF REQ_F_CREDS is set */
 	const struct cred		*creds;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__io_get_cqe`
- 外部函数：`__io_sq_thread`
- 外部函数：`application`
- 外部函数：`head`
- 外部函数：`int`
- 外部函数：`io_put_task`
- 外部函数：`io_ring_exit_work`
- 外部函数：`io_sq_thread`
- 外部函数：`io_uring_cmd_insert_cancelable`
- 外部函数：`io_uring_register`
- 外部函数：`offsets`
- 外部函数：`sizes`
- 外部函数：`uring_cmd`
- 大写宏：`CONFIG_FUTEX`
- 大写宏：`CONFIG_NET_RX_BUSY_POLL`
- 大写宏：`COW`
- 大写宏：`DECLARE_BITMAP`
- 大写宏：`DECLARE_HASHTABLE`
- 大写宏：`IFF`
- 大写宏：`IOPOLL`
- 大写宏：`IORING_FEAT_FAST_POLL`
- 大写宏：`IORING_OFF_SQES`
- 大写宏：`IORING_OP_`
- 大写宏：`IORING_OP_LAST`
- 大写宏：`IORING_OP_POLL_ADD`
- 大写宏：`IORING_REGISTER_`
- 大写宏：`IORING_REGISTER_LAST`
- 大写宏：`IORING_SETUP_SQPOLL`
- 大写宏：`IORING_SQ_NEED_WAKEUP`
- 大写宏：`IO_RING_F_`
- 大写宏：`NOTE`
- 大写宏：`REQ_F_`
- 大写宏：`REQ_F_BUFFER_SELECTED`
- 大写宏：`REQ_F_CREDS`
- 大写宏：`REQ_F_HARDLINK`
- 大写宏：`REQ_F_LINK`
- 大写宏：`SEND_ZC`
- 大写宏：`SQPOLL`
- 外部类型：`After`
- 外部类型：`Any`
- 外部类型：`As`
- 外部类型：`Bitmasks`
- 外部类型：`CPUs`
- 外部类型：`CQEs`
- 外部类型：`Can`
- 外部类型：`Consumer`
- 外部类型：`Deliberately`
- 外部类型：`Each`
- 外部类型：`Expected`
- 外部类型：`Fixed`
- 外部类型：`For`
- 外部类型：`Head`
- 外部类型：`Hybrid`
- 外部类型：`Keep`
- 外部类型：`List`
- 外部类型：`Modifications`
- 外部类型：`Number`
- 外部类型：`Only`
- 外部类型：`Protection`
- 外部类型：`Ring`
- 外部类型：`Runtime`
- 外部类型：`So`
- 外部类型：`Stores`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`We`
- 外部类型：`Written`
- 外部类型：`__poll_t`
- 外部类型：`async_poll`
- 外部类型：`atomic_t`
- 外部类型：`blk_plug`
- 外部类型：`callback_head`
- 外部类型：`clockid_t`
- 外部类型：`completion`
- 外部类型：`cred`
- 外部类型：`definition`
- 外部类型：`dma_buf_io_map`
- 外部类型：`file`
- 外部类型：`hlist_head`
- 外部类型：`hlist_node`
- 外部类型：`io_bpf_filter`
- 外部类型：`io_buffer`
- 外部类型：`io_ev_fd`
- 外部类型：`io_rsrc_node`
- 外部类型：`io_sq_data`
- 外部类型：`io_task_work`
- 外部类型：`io_uring_bpf_ops`
- 外部类型：`io_uring_cqe`
- 外部类型：`io_uring_sqe`
- 外部类型：`io_wq`
- 外部类型：`io_wq_hash`
- 外部类型：`io_zcrx_ifq`
- 外部类型：`iou_loop_params`
- 外部类型：`kcov_common_handle_id`
- 外部类型：`ktime_t`
- 外部类型：`list_head`
- 外部类型：`llist_node`
- 外部类型：`members`
- 外部类型：`mm_struct`
- 外部类型：`mutex`
- 外部类型：`page`
- 外部类型：`percpu_counter`
- 外部类型：`percpu_ref`
- 外部类型：`raw_spinlock_t`
- 外部类型：`rcu_head`
- 外部类型：`rcu_work`
- 外部类型：`refcount_t`
- 外部类型：`size_t`
- 外部类型：`spinlock_t`
- 外部类型：`task_struct`
- 外部类型：`task_work_notify_mode`
- 外部类型：`tk_offsets`
- 外部类型：`user_struct`
- 外部类型：`wait_queue_head`
- 外部类型：`work_struct`
- 外部类型：`xarray`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-cd1dd113eb` → 本草稿移入 `cases/defect/auto-linux-cd1dd113eb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
