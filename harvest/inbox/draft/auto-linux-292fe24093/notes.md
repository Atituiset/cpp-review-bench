# auto-linux-292fe24093

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3](https://github.com/torvalds/linux/commit/0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 88 |
| 编译错误数（gcc syntax-only） | 278（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3 (https://github.com/torvalds/linux/commit/0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 875；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0810bd27d7bbccb4f579f1fbb1afc98687c4c7c3 Merge tag 'uml-fixes-7.4-rc6' of git://git.kernel.org/pub/scm/linux/kernel/git/uml/linux :: PR 修复动作推断：修复前越界访问（加边界/长度检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -108,7 +108,7 @@ static void vector_reset_stats(struct vector_private *vp)
 	/* We reuse the existing queue locks for stats */
 
 	/* RX stats are modified with RX head_lock held
-	 * in vector_poll.
+	 * in vector_poll when using vector RX.
 	 */
 
 	if (vp->rx_queue)
@@ -119,26 +119,22 @@ static void vector_reset_stats(struct vector_private *vp)
 	vp->estats.rx_encaps_errors = 0;
 	vp->estats.sg_ok = 0;
 	vp->estats.sg_linearized = 0;
-
 	if (vp->rx_queue)
 		spin_unlock(&vp->rx_queue->head_lock);
 
-
 	/* TX stats are modified with TX head_lock held
-	 * in vector_send.
+	 * in vector_send when doing vector TX.
 	 */
 
 	if (vp->tx_queue)
 		spin_lock(&vp->tx_queue->head_lock);
-
 	vp->estats.tx_timeout_count = 0;
 	vp->estats.tx_restart_queue = 0;
 	vp->estats.tx_kicks = 0;
 	vp->estats.tx_flow_control_xon = 0;
 	vp->estats.tx_flow_control_xoff = 0;
 	vp->estats.tx_queue_max = 0;
 	vp->estats.tx_queue_running_average = 0;
-
 	if (vp->tx_queue)
 		spin_unlock(&vp->tx_queue->head_lock);
 
@@ -236,6 +232,11 @@ static int get_transport_options(struct arglist *def)
 		}
 	}
 
+	if (get_depth(def) <= 0) {
+		vec_rx = 0;
+		vec_tx = 0;
+	}
+
 	if (get_bpf_flash(def))
 		result = VECTOR_BPF_FLASH;
 
@@ -416,6 +417,7 @@ static int vector_send(struct vector_queue *qi)
 		/* update queue_depth to current value */
 		while (atomic_read(&qi->queue_depth) > 0) {
 			/* Calculate the start of the vector */
+			smp_rmb();
 			send_len = atomic_read(&qi->queue_depth);
 			send_from = qi->mmsg_vector;
 			send_from += qi->head;
@@ -872,18 +874,17 @@ static int vector_legacy_rx(struct vector_private *vp)
 	}
 
 	if (skb != NULL) {
-		if (pkt_len > vp->header_size) {
-			if (vp->header_size > 0) {
+		if (pkt_len > vp->rx_header_size) {
+			if (vp->rx_header_size > 0) {
 				header_check = vp->verify_header(
 					vp->header_rxbuffer, skb, vp);
 				if (header_check < 0) {
 					dev_kfree_skb_irq(skb);
 					vp->dev->stats.rx_dropped++;
-					vp->estats.rx_encaps_errors++;
+					dev_kfree_skb_irq(skb);
 					return 0;
 				}
 				if (header_check > 0) {
-					vp->estats.rx_csum_offload_good++;
 					skb->ip_summed = CHECKSUM_UNNECESSARY;
 				}
 			}
@@ -988,7 +989,7 @@ static int vector_mmsg_rx(struct vector_private *vp, int budget)
 
 	for (i = 0; i < packet_count; i++) {
 		skb = (*skbuff_vector);
-		if (mmsg_vector->msg_len > vp->header_size) {
+		if (mmsg_vector->msg_len > vp->rx_header_size) {
 			if (vp->header_size > 0) {
 				header_check = vp->verify_header(
 					mmsg_vector->msg_hdr.msg_iov->iov_base,
@@ -1119,7 +1120,8 @@ static int vector_net_close(struct net_device *dev)
 	struct vector_private *vp = netdev_priv(dev);
 
 	netif_stop_queue(dev);
-	timer_delete(&vp->tl);
+	if (vp->options & VECTOR_TX)
+		timer_shutdown_sync(&vp->tl);
 
 	vp->opened = false;
 
@@ -1135,8 +1137,12 @@ static int vector_net_close(struct net_device *dev)
 		um_free_irq(vp->tx_irq, dev);
 		vp->tx_irq = 0;
 	}
-	napi_disable(&vp->napi);
-	netif_napi_del(&vp->napi);
+	/* vector_net_open() may fail before setting up NAPI */
+	if (vp->napi_enabled) {
+		napi_disable(&vp->napi);
+		netif_napi_del(&vp->napi);
+		vp->napi_enabled = false;
+	}
 	if (vp->fds->rx_fd > 0) {
 		if (vp->bpf)
 			uml_vector_detach_bpf(vp->fds->rx_fd, vp->bpf);
@@ -1250,10 +1256,15 @@ static int vector_net_open(struct net_device *dev)
 		if (vp->header_txbuffer == NULL)
 			goto out_close;
 	}
+	if ((vp->options & (VECTOR_TX | VECTOR_RX)) &&
+			(get_depth(vp->parsed) > (NAPI_POLL_WEIGHT << 2)))
+		netif_napi_add_weight(vp->dev, &vp->napi, vector_poll,
+				      get_depth(vp->parsed));
+	else
+		netif_napi_add_weight(vp->dev, &vp->napi, vector_poll, NAPI_POLL_WEIGHT);
 
-	netif_napi_add_weight(vp->dev, &vp->napi, vector_poll,
-			      get_depth(vp->parsed));
 	napi_enable(&vp->napi);
+	vp->napi_enabled = true;
 
 	/* READ IRQ */
 	err = um_request_irq(
@@ -1310,6 +1321,7 @@ static int vector_net_open(struct net_device *dev)
 
 	if ((vp->options & VECTOR_TX) != 0)
 		add_timer(&v
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`add_timer`
- 外部函数：`alloc_skb_with_frags`
- 外部函数：`atomic_add`
- 外部函数：`atomic_read`
- 外部函数：`atomic_set`
- 外部函数：`atomic_sub`
- 外部函数：`container_of`
- 外部函数：`dev_consume_skb_any`
- 外部函数：`dev_kfree_skb_any`
- 外部函数：`dev_kfree_skb_irq`
- 外部函数：`eth_type_trans`
- 外部函数：`kfree`
- 外部函数：`kstrtoul`
- 外部函数：`memcpy`
- 外部函数：`napi_complete_done`
- 外部函数：`napi_disable`
- 外部函数：`napi_enable`
- 外部函数：`napi_gro_receive`
- 外部函数：`napi_schedule`
- 外部函数：`net_ratelimit`
- 外部函数：`netdev_completed_queue`
- 外部函数：`netdev_err`
- 外部函数：`netdev_priv`
- 外部函数：`netif_napi_add_weight`
- 外部函数：`netif_napi_del`
- 外部函数：`netif_stop_queue`
- 外部函数：`netif_wake_queue`
- 外部函数：`os_close_file`
- 外部函数：`pskb_trim`
- 外部函数：`skb_frag_address_safe`
- 外部函数：`skb_frag_size`
- 外部函数：`skb_put`
- 外部函数：`skb_reserve`
- 外部函数：`skb_reset_mac_header`
- 外部函数：`skb_shinfo`
- 外部函数：`spin_lock`
- 外部函数：`spin_trylock`
- 外部函数：`spin_unlock`
- 外部函数：`timer_delete`
- 外部函数：`um_free_irq`
- 外部函数：`um_request_irq`
- 外部函数：`uml_vector_detach_bpf`
- 外部函数：`uml_vector_fetch_arg`
- 外部函数：`uml_vector_recvmmsg`
- 外部函数：`uml_vector_recvmsg`
- 外部函数：`uml_vector_sendmmsg`
- 外部函数：`verify_header`
- 大写宏：`CHECKSUM_NONE`
- 大写宏：`CHECKSUM_UNNECESSARY`
- 大写宏：`GFP_ATOMIC`
- 大写宏：`IOV`
- 大写宏：`IRQ`
- 大写宏：`IRQS`
- 大写宏：`MAX_SKB_FRAGS`
- 大写宏：`NULL`
- 大写宏：`READ`
- 大写宏：`VECTOR_BPF_FLASH`
- 大写宏：`VECTOR_RX`
- 大写宏：`VECTOR_TX`
- 外部类型：`Adjust`
- 外部类型：`Calculate`
- 外部类型：`Disable`
- 外部类型：`Fire`
- 外部类型：`For`
- 外部类型：`Gun`
- 外部类型：`It`
- 外部类型：`Lazy`
- 外部类型：`Move`
- 外部类型：`Overlay`
- 外部类型：`Read`
- 外部类型：`Refresh`
- 外部类型：`Restart`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`We`
- 外部类型：`arglist`
- 外部类型：`ethtool_coalesce`
- 外部类型：`iovec`
- 外部类型：`kernel_ethtool_coalesce`
- 外部类型：`mmsghdr`
- 外部类型：`napi_struct`
- 外部类型：`net_device`
- 外部类型：`netlink_ext_ack`
- 外部类型：`sk_buff`
- 外部类型：`skb_frag_t`
- 外部类型：`user_msghdr`
- 外部类型：`vector_estats`
- 外部类型：`vector_private`
- 外部类型：`vector_queue`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-292fe24093` → 本草稿移入 `cases/defect/auto-linux-292fe24093/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
