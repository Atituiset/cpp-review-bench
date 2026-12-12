# auto-linux-d5d0181549

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#c7e6e95444f8ce006354c276220cbcf1948d086a](https://github.com/torvalds/linux/commit/c7e6e95444f8ce006354c276220cbcf1948d086a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 122 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c7e6e95444f8ce006354c276220cbcf1948d086a (https://github.com/torvalds/linux/commit/c7e6e95444f8ce006354c276220cbcf1948d086a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 89；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c7e6e95444f8ce006354c276220cbcf1948d086a Merge tag 'ksmbd-for-7.4-rc7' of git://git.kernel.org/pub/scm/linux/kernel/git/linkinjeon/smb :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -24,6 +24,7 @@ int smbdirect_accept_connect_request(struct smbdirect_socket *sc,
 	u8 peer_responder_resources;
 	struct rdma_conn_param conn_param;
 	__be32 ird_ord_hdr[2];
+	unsigned long flags;
 	int ret;
 
 	/*
@@ -86,8 +87,15 @@ int smbdirect_accept_connect_request(struct smbdirect_socket *sc,
 	}
 
 	recv_io = smbdirect_connection_get_recv_io(sc);
-	if (WARN_ON_ONCE(!recv_io)) {
-		ret = -EINVAL;
+	if (!recv_io) {
+		/*
+		 * The pool was just filled, so only a concurrent
+		 * teardown, which sets first_error, makes
+		 * smbdirect_connection_get_recv_io() fail here.
+		 */
+		ret = READ_ONCE(sc->first_error);
+		if (WARN_ON_ONCE(!ret))
+			ret = -EINVAL;
 		smbdirect_log_rdma_event(sc, SMBDIRECT_LOG_ERR,
 			"smbdirect_connection_get_recv_io() failed %1pe\n",
 			SMBDIRECT_DEBUG_ERR_PTR(ret));
@@ -113,9 +121,11 @@ int smbdirect_accept_connect_request(struct smbdirect_socket *sc,
 	 */
 	recv_io = NULL;
 
-	/* already checked with SMBDIRECT_CHECK_STATUS_WARN above */
-	WARN_ON_ONCE(sc->status != SMBDIRECT_SOCKET_CREATED);
-	sc->status = SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_CREATED,
+					 SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED)) {
+		ret = sc->first_error;
+		goto cleanup;
+	}
 
 	/*
 	 * We already negotiated sp->initiator_depth
@@ -138,9 +148,11 @@ int smbdirect_accept_connect_request(struct smbdirect_socket *sc,
 	conn_param.rnr_retry_count = SMBDIRECT_RDMA_CM_RNR_RETRY;
 	conn_param.flow_control = 0;
 
-	/* explicitly set above */
-	WARN_ON_ONCE(sc->status != SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED);
-	sc->status = SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED,
+					 SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING)) {
+		ret = sc->first_error;
+		goto cleanup;
+	}
 	ret = rdma_accept(sc->rdma.cm_id, &conn_param);
 	if (ret) {
 		smbdirect_log_rdma_event(sc, SMBDIRECT_LOG_ERR,
@@ -152,11 +164,17 @@ int smbdirect_accept_connect_request(struct smbdirect_socket *sc,
 	/*
 	 * start with the negotiate timeout and SMBDIRECT_KEEPALIVE_PENDING
 	 * so that the timer will cause a disconnect.
+	 *
+	 * Only if the teardown didn't start, see cleanup_lock.
 	 */
-	INIT_DELAYED_WORK(&sc->idle.timer_work, smbdirect_connection_idle_timer_work);
-	sc->idle.keepalive = SMBDIRECT_KEEPALIVE_PENDING;
-	mod_delayed_work(sc->workqueues.idle, &sc->idle.timer_work,
-			 msecs_to_jiffies(sp->negotiate_timeout_msec));
+	spin_lock_irqsave(&sc->cleanup_lock, flags);
+	if (!sc->first_error) {
+		INIT_DELAYED_WORK(&sc->idle.timer_work, smbdirect_connection_idle_timer_work);
+		sc->idle.keepalive = SMBDIRECT_KEEPALIVE_PENDING;
+		mod_delayed_work(sc->workqueues.idle, &sc->idle.timer_work,
+				 msecs_to_jiffies(sp->negotiate_timeout_msec));
+	}
+	spin_unlock_irqrestore(&sc->cleanup_lock, flags);
 
 	return 0;
 
@@ -287,13 +305,13 @@ static void smbdirect_accept_negotiate_recv_done(struct ib_cq *cq, struct ib_wc
 	 * smbdirect_accept_rdma_event_handler() will do it, when
 	 * RDMA_CM_EVENT_ESTABLISHED arrived.
 	 */
-	spin_lock_irqsave(&sc->connect.lock, flags);
+	spin_lock_irqsave(&sc->cleanup_lock, flags);
 	if (!sc->first_error) {
 		INIT_WORK(&sc->connect.work, smbdirect_accept_negotiate_recv_work);
 		if (sc->status == SMBDIRECT_SOCKET_NEGOTIATE_NEEDED)
 			queue_work(sc->workqueues.accept, &sc->connect.work);
 	}
-	spin_unlock_irqrestore(&sc->connect.lock, flags);
+	spin_unlock_irqrestore(&sc->cleanup_lock, flags);
 
 	return;
 
@@ -332,6 +350,13 @@ static void smbdirect_accept_negotiate_recv_work(struct work_struct *work)
 	 */
 	disable_work(work);
 
+	/*
+	 * The idle timer may queue immediate_work as soon as
+	 * smbdirect_socket_accept() changed the status to
+	 * SMBDIRECT_SOCKET_CONNECTED.
+	 */
+	smbdirect_connection_init_immediate_work(sc);
+
 	/*
 	 * Reset timer to the keepalive interval in
 	 * order to trigger our next keepalive message.
@@ -357,7 +382,9 @@ static void smbdirect_accept_negotiate_recv_work(struct wor
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`container_of`
- 外部函数：`disable_work`
- 外部函数：`le16_to_cpu`
- 外部函数：`le32_to_cpu`
- 外部函数：`list_del`
- 外部函数：`max_t`
- 外部函数：`min_t`
- 外部函数：`mod_delayed_work`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`queue_work`
- 外部函数：`rdma_accept`
- 外部函数：`smbdirect_accept_negotiate_recv_done`
- 外部函数：`smbdirect_accept_rdma_event_handler`
- 外部函数：`smbdirect_connection_get_recv_io`
- 外部函数：`smbdirect_connection_put_recv_io`
- 外部函数：`smbdirect_connection_reassembly_first_recv_io`
- 外部函数：`smbdirect_connection_recv_io_refill`
- 外部函数：`smbdirect_log_negotiate`
- 外部函数：`smbdirect_log_rdma_event`
- 外部函数：`smbdirect_socket_schedule_cleanup`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irqrestore`
- 大写宏：`ECONNABORTED`
- 大写宏：`EINVAL`
- 大写宏：`INIT_DELAYED_WORK`
- 大写宏：`INIT_WORK`
- 大写宏：`NULL`
- 大写宏：`RDMA_CM_EVENT_ESTABLISHED`
- 大写宏：`SMBDIRECT_CHECK_STATUS_DISCONNECT`
- 大写宏：`SMBDIRECT_CHECK_STATUS_WARN`
- 大写宏：`SMBDIRECT_DEBUG_ERR_PTR`
- 大写宏：`SMBDIRECT_KEEPALIVE_NONE`
- 大写宏：`SMBDIRECT_KEEPALIVE_PENDING`
- 大写宏：`SMBDIRECT_LOG_ERR`
- 大写宏：`SMBDIRECT_LOG_INFO`
- 大写宏：`SMBDIRECT_MIN_FRAGMENTED_SIZE`
- 大写宏：`SMBDIRECT_MIN_RECEIVE_SIZE`
- 大写宏：`SMBDIRECT_RDMA_CM_RNR_RETRY`
- 大写宏：`SMBDIRECT_SOCKET_CREATED`
- 大写宏：`SMBDIRECT_SOCKET_NEGOTIATE_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_NEGOTIATE_RUNNING`
- 大写宏：`SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING`
- 大写宏：`SMBDIRECT_V1`
- 大写宏：`STATUS_NOT_SUPPORTED`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`Assume`
- 外部类型：`At`
- 外部类型：`CreditsRequested`
- 外部类型：`If`
- 外部类型：`MaxFragmentedSize`
- 外部类型：`MaxRecvSize`
- 外部类型：`MaxVersion`
- 外部类型：`MinVersion`
- 外部类型：`Note`
- 外部类型：`PreferredSendSize`
- 外部类型：`ReqIn`
- 外部类型：`Reset`
- 外部类型：`The`
- 外部类型：`We`
- 外部类型：`rdma_conn_param`
- 外部类型：`smbdirect_negotiate_req`
- 外部类型：`smbdirect_recv_io`
- 外部类型：`smbdirect_socket`
- 外部类型：`smbdirect_socket_parameters`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-d5d0181549` → 本草稿移入 `cases/defect/auto-linux-d5d0181549/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
