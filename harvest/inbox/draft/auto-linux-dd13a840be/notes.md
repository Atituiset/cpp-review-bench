# auto-linux-dd13a840be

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
| 外部依赖数（dep_count） | 119 |
| 编译错误数（gcc syntax-only） | 124（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c7e6e95444f8ce006354c276220cbcf1948d086a (https://github.com/torvalds/linux/commit/c7e6e95444f8ce006354c276220cbcf1948d086a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 410；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c7e6e95444f8ce006354c276220cbcf1948d086a Merge tag 'ksmbd-for-7.4-rc7' of git://git.kernel.org/pub/scm/linux/kernel/git/linkinjeon/smb :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -70,7 +70,9 @@ static int smbdirect_connect_setup_connection(struct smbdirect_socket *sc)
 
 	if (SMBDIRECT_CHECK_STATUS_WARN(sc, SMBDIRECT_SOCKET_CREATED))
 		return -EINVAL;
-	sc->status = SMBDIRECT_SOCKET_RESOLVE_ADDR_NEEDED;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_CREATED,
+					 SMBDIRECT_SOCKET_RESOLVE_ADDR_NEEDED))
+		return sc->first_error;
 
 	return 0;
 }
@@ -91,7 +93,9 @@ static int smbdirect_connect_resolve_addr(struct smbdirect_socket *sc,
 
 	if (SMBDIRECT_CHECK_STATUS_WARN(sc, SMBDIRECT_SOCKET_RESOLVE_ADDR_NEEDED))
 		return -EINVAL;
-	sc->status = SMBDIRECT_SOCKET_RESOLVE_ADDR_RUNNING;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_RESOLVE_ADDR_NEEDED,
+					 SMBDIRECT_SOCKET_RESOLVE_ADDR_RUNNING))
+		return sc->first_error;
 	sc->rdma.expected_event = RDMA_CM_EVENT_ADDR_RESOLVED;
 	ret = rdma_resolve_addr(sc->rdma.cm_id, src_addr, dst_addr,
 				sp->resolve_addr_timeout_msec);
@@ -112,7 +116,9 @@ static int smbdirect_connect_resolve_route(struct smbdirect_socket *sc)
 
 	if (SMBDIRECT_CHECK_STATUS_DISCONNECT(sc, SMBDIRECT_SOCKET_RESOLVE_ROUTE_NEEDED))
 		return sc->first_error;
-	sc->status = SMBDIRECT_SOCKET_RESOLVE_ROUTE_RUNNING;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_RESOLVE_ROUTE_NEEDED,
+					 SMBDIRECT_SOCKET_RESOLVE_ROUTE_RUNNING))
+		return sc->first_error;
 	sc->rdma.expected_event = RDMA_CM_EVENT_ROUTE_RESOLVED;
 	ret = rdma_resolve_route(sc->rdma.cm_id, sp->resolve_route_timeout_msec);
 	if (ret) {
@@ -130,6 +136,7 @@ static int smbdirect_connect_rdma_connect(struct smbdirect_socket *sc)
 	struct smbdirect_socket_parameters *sp = &sc->parameters;
 	struct rdma_conn_param conn_param;
 	__be32 ird_ord_hdr[2];
+	unsigned long flags;
 	int ret;
 
 	sc->ib.dev = sc->rdma.cm_id->device;
@@ -218,7 +225,9 @@ static int smbdirect_connect_rdma_connect(struct smbdirect_socket *sc)
 
 	if (SMBDIRECT_CHECK_STATUS_DISCONNECT(sc, SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED))
 		return sc->first_error;
-	sc->status = SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING;
+	if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED,
+					 SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING))
+		return sc->first_error;
 	sc->rdma.expected_event = RDMA_CM_EVENT_ESTABLISHED;
 	ret = rdma_connect_locked(sc->rdma.cm_id, &conn_param);
 	if (ret) {
@@ -231,11 +240,17 @@ static int smbdirect_connect_rdma_connect(struct smbdirect_socket *sc)
 	/*
 	 * start with the rdma connect timeout and SMBDIRECT_KEEPALIVE_PENDING
 	 * so that the timer will cause a disconnect.
+	 *
+	 * Only if the teardown didn't start, see cleanup_lock.
 	 */
-	INIT_DELAYED_WORK(&sc->idle.timer_work, smbdirect_connection_idle_timer_work);
-	sc->idle.keepalive = SMBDIRECT_KEEPALIVE_PENDING;
-	mod_delayed_work(sc->workqueues.idle, &sc->idle.timer_work,
-			 msecs_to_jiffies(sp->rdma_connect_timeout_msec));
+	spin_lock_irqsave(&sc->cleanup_lock, flags);
+	if (!sc->first_error) {
+		INIT_DELAYED_WORK(&sc->idle.timer_work, smbdirect_connection_idle_timer_work);
+		sc->idle.keepalive = SMBDIRECT_KEEPALIVE_PENDING;
+		mod_delayed_work(sc->workqueues.idle, &sc->idle.timer_work,
+				 msecs_to_jiffies(sp->rdma_connect_timeout_msec));
+	}
+	spin_unlock_irqrestore(&sc->cleanup_lock, flags);
 
 	return 0;
 }
@@ -306,7 +321,9 @@ static int smbdirect_connect_rdma_event_handler(struct rdma_cm_id *id,
 	case RDMA_CM_EVENT_ADDR_RESOLVED:
 		if (SMBDIRECT_CHECK_STATUS_DISCONNECT(sc, SMBDIRECT_SOCKET_RESOLVE_ADDR_RUNNING))
 			return 0;
-		sc->status = SMBDIRECT_SOCKET_RESOLVE_ROUTE_NEEDED;
+		if (!smbdirect_socket_set_status(sc, SMBDIRECT_SOCKET_RESOLVE_ADDR_RUNNING,
+						 SMBDIRECT_SOCKET_RESOLVE_ROUTE_NEEDED))
+			return 0;
 
 		ret = smbdirect_connect_resolve_route(sc);
 		if (ret)
@@ -316,7 +333,9 @@ static int smbdirect_connect_rdma_event_handler(struct rdma_cm_id *id,
 	case RDMA_CM_EVENT_ROUTE_RESOLVED:
 		if (SMBDIRECT_CHECK_STATUS_DISCONNECT(sc, SMBDIRECT_SOCKET_RESOLVE_ROUTE_RUNNING))
 			return 0;
-		sc->status = SMBDIRECT_SOCKET_RD
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atomic_dec`
- 外部函数：`atomic_set`
- 外部函数：`container_of`
- 外部函数：`cpu_to_be32`
- 外部函数：`disable_work`
- 外部函数：`le16_to_cpu`
- 外部函数：`le32_to_cpu`
- 外部函数：`list_del`
- 外部函数：`list_for_each_entry`
- 外部函数：`max_t`
- 外部函数：`memset`
- 外部函数：`min3`
- 外部函数：`min_t`
- 外部函数：`mod_delayed_work`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`queue_work`
- 外部函数：`rdma_connect_locked`
- 外部函数：`rdma_ib_or_roce`
- 外部函数：`rdma_protocol_iwarp`
- 外部函数：`rdma_resolve_addr`
- 外部函数：`rdma_resolve_route`
- 外部函数：`smbdirect_connect_negotiate_recv_done`
- 外部函数：`smbdirect_connection_create_mem_pools`
- 外部函数：`smbdirect_connection_create_mr_list`
- 外部函数：`smbdirect_connection_create_qp`
- 外部函数：`smbdirect_connection_free_send_io`
- 外部函数：`smbdirect_connection_get_recv_io`
- 外部函数：`smbdirect_connection_negotiation_done`
- 外部函数：`smbdirect_connection_put_recv_io`
- 外部函数：`smbdirect_connection_reassembly_first_recv_io`
- 外部函数：`smbdirect_connection_recv_io_refill`
- 外部函数：`smbdirect_frwr_is_supported`
- 外部函数：`smbdirect_log_negotiate`
- 外部函数：`smbdirect_log_rdma_event`
- 外部函数：`smbdirect_log_rdma_mr`
- 外部函数：`smbdirect_socket_schedule_cleanup`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`unlikely`
- 大写宏：`ECONNABORTED`
- 大写宏：`ECONNREFUSED`
- 大写宏：`EINVAL`
- 大写宏：`EPROTONOSUPPORT`
- 大写宏：`FRWR`
- 大写宏：`IBK_SG_GAPS_REG`
- 大写宏：`IB_DEVICE_NAME_MAX`
- 大写宏：`IB_MR_TYPE_MEM_REG`
- 大写宏：`IB_MR_TYPE_SG_GAPS`
- 大写宏：`IB_WC_SEND`
- 大写宏：`IB_WC_SUCCESS`
- 大写宏：`IB_WC_WR_FLUSH_ERR`
- 大写宏：`INIT_DELAYED_WORK`
- 大写宏：`INIT_WORK`
- 大写宏：`IRD`
- 大写宏：`NULL`
- 大写宏：`ORD`
- 大写宏：`PAGE_SIZE`
- 大写宏：`RDMA_CM_EVENT_ADDR_RESOLVED`
- 大写宏：`RDMA_CM_EVENT_ESTABLISHED`
- 大写宏：`RDMA_CM_EVENT_ROUTE_RESOLVED`
- 大写宏：`SMBDIRECT_CHECK_STATUS_DISCONNECT`
- 大写宏：`SMBDIRECT_CHECK_STATUS_WARN`
- 大写宏：`SMBDIRECT_DEBUG_ERR_PTR`
- 大写宏：`SMBDIRECT_EXPECT_DATA_TRANSFER`
- 大写宏：`SMBDIRECT_FLAG_PORT_RANGE_ONLY_IB`
- 大写宏：`SMBDIRECT_FLAG_PORT_RANGE_ONLY_IW`
- 大写宏：`SMBDIRECT_KEEPALIVE_NONE`
- 大写宏：`SMBDIRECT_KEEPALIVE_PENDING`
- 大写宏：`SMBDIRECT_LOG_ERR`
- 大写宏：`SMBDIRECT_LOG_INFO`
- 大写宏：`SMBDIRECT_MIN_FRAGMENTED_SIZE`
- 大写宏：`SMBDIRECT_MIN_RECEIVE_SIZE`
- 大写宏：`SMBDIRECT_RDMA_CM_RETRY`
- 大写宏：`SMBDIRECT_RDMA_CM_RNR_RETRY`
- 大写宏：`SMBDIRECT_SOCKET_CREATED`
- 大写宏：`SMBDIRECT_SOCKET_NEGOTIATE_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_NEGOTIATE_RUNNING`
- 大写宏：`SMBDIRECT_SOCKET_RDMA_CONNECT_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_RDMA_CONNECT_RUNNING`
- 大写宏：`SMBDIRECT_SOCKET_RESOLVE_ADDR_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_RESOLVE_ADDR_RUNNING`
- 大写宏：`SMBDIRECT_SOCKET_RESOLVE_ROUTE_NEEDED`
- 大写宏：`SMBDIRECT_SOCKET_RESOLVE_ROUTE_RUNNING`
- 大写宏：`SMBDIRECT_V1`
- 大写宏：`STATUS_SUCCESS`
- 大写宏：`TODO`
- 大写宏：`U8_MAX`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`At`
- 外部类型：`But`
- 外部类型：`CreditsGranted`
- 外部类型：`CreditsRequested`
- 外部类型：`Device`
- 外部类型：`Fast`
- 外部类型：`Here`
- 外部类型：`If`
- 外部类型：`Make`
- 外部类型：`MaxFragmentedSize`
- 外部类型：`MaxReadWriteSize`
- 外部类型：`MaxRecvSize`
- 外部类型：`MaxVersion`
- 外部类型：`MinVersion`
- 外部类型：`Need`
- 外部类型：`NegotiatedVersion`
- 外部类型：`Not`
- 外部类型：`Note`
- 外部类型：`PreferredSendSize`
- 外部类型：`Prepare`
- 外部类型：`Registration`
- 外部类型：`RepIn`
- 外部类型：`Reset`
- 外部类型：`So`
- 外部类型：`Status`
- 外部类型：`We`
- 外部类型：`Work`
- 外部类型：`rdma_conn_param`
- 外部类型：`smbdirect_negotiate_resp`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-dd13a840be` → 本草稿移入 `cases/defect/auto-linux-dd13a840be/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
