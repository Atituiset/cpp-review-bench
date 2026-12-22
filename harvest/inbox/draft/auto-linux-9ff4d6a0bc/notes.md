# auto-linux-9ff4d6a0bc

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#c912c0c963de8cfd561de2f7711a06eb3a623f6c](https://github.com/torvalds/linux/commit/c912c0c963de8cfd561de2f7711a06eb3a623f6c) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 413 |
| 编译错误数（gcc syntax-only） | 158（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c912c0c963de8cfd561de2f7711a06eb3a623f6c (https://github.com/torvalds/linux/commit/c912c0c963de8cfd561de2f7711a06eb3a623f6c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1017；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c912c0c963de8cfd561de2f7711a06eb3a623f6c Merge tag 'for-linus' of git://git.kernel.org/pub/scm/linux/kernel/git/rdma/rdma :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -188,7 +188,7 @@ struct cm_work {
 	struct list_head list;
 	struct cm_port *port;
 	struct ib_mad_recv_wc *mad_recv_wc;	/* Received MADs */
-	__be32 local_id;			/* Established / timewait */
+	__be32 local_id;			/* Established / timewait, local events */
 	__be32 remote_id;
 	struct ib_cm_event cm_event;
 	struct sa_path_rec path[];
@@ -246,6 +246,10 @@ struct cm_id_private {
 
 	struct list_head work_list;
 	atomic_t work_count;
+	/* For an event ib_cm generates itself, see cm_alloc_local_work() */
+	struct cm_work *local_work;
+	/* Set by cm_destroy_id(), protected by lock */
+	bool destroying;
 
 	struct rdma_ucm_ece ece;
 };
@@ -734,11 +738,12 @@ cm_insert_remote_id(struct cm_timewait_info *timewait_info)
 static struct cm_id_private *cm_find_remote_id(__be64 remote_ca_guid,
 					       __be32 remote_id)
 {
-	struct rb_node *node = cm.remote_id_table.rb_node;
+	struct rb_node *node;
 	struct cm_timewait_info *timewait_info;
 	struct cm_id_private *res = NULL;
 
 	spin_lock_irq(&cm.lock);
+	node = cm.remote_id_table.rb_node;
 	while (node) {
 		timewait_info = rb_entry(node, struct cm_timewait_info,
 					 remote_id_node);
@@ -903,27 +908,41 @@ static void cm_free_work(struct cm_work *work)
 	kfree(work);
 }
 
+/*
+ * To deliver the event to the user callback we have to drop the
+ * spinlock, however, we need to ensure that the user callback is single
+ * threaded and receives events in the temporal order. If there are
+ * already events being processed then thread new events onto a list,
+ * the thread currently processing will pick them up, or the local work
+ * queued on cm.wq that will process them, see cm_queue_local_work_locked().
+ * Returns true if the caller has to process the work itself.
+ */
+static bool cm_add_work_locked(struct cm_id_private *cm_id_priv,
+			       struct cm_work *work)
+{
+	lockdep_assert_held(&cm_id_priv->lock);
+
+	if (atomic_inc_and_test(&cm_id_priv->work_count))
+		return true;
+
+	list_add_tail(&work->list, &cm_id_priv->work_list);
+	return false;
+}
+
 static void cm_queue_work_unlock(struct cm_id_private *cm_id_priv,
 				 struct cm_work *work)
 	__releases(&cm_id_priv->lock)
 {
 	bool immediate;
 
-	/*
-	 * To deliver the event to the user callback we have the drop the
-	 * spinlock, however, we need to ensure that the user callback is single
-	 * threaded and receives events in the temporal order. If there are
-	 * already events being processed then thread new events onto a list,
-	 * the thread currently processing will pick them up.
-	 */
-	immediate = atomic_inc_and_test(&cm_id_priv->work_count);
+	immediate = cm_add_work_locked(cm_id_priv, work);
 	if (!immediate) {
-		list_add_tail(&work->list, &cm_id_priv->work_list);
 		/*
 		 * This routine always consumes incoming reference. Once queued
 		 * to the work_list then a reference is held by the thread
-		 * currently running cm_process_work() and this reference is not
-		 * needed.
+		 * currently running cm_process_work(), or the local work queued
+		 * on cm.wq will take one, and cm_destroy_id() frees what's left
+		 * on the work_list, so this reference is not needed.
 		 */
 		cm_deref_id(cm_id_priv);
 	}
@@ -987,7 +1006,50 @@ static struct cm_timewait_info *cm_create_timewait_info(__be32 local_id)
 	return timewait_info;
 }
 
-static void cm_enter_timewait(struct cm_id_private *cm_id_priv)
+/* Queues the work on cm.wq, unless the device started its remove_one */
+static bool cm_queue_delayed_work(struct cm_device *cm_dev,
+				  struct delayed_work *dwork,
+				  unsigned long delay)
+{
+	unsigned long flags;
+	bool queued = false;
+
+	spin_lock_irqsave(&cm.lock, flags);
+	if (!cm_dev->going_down)
+		queued = queue_delayed_work(cm.wq, dwork, delay);
+	spin_unlock_irqrestore(&cm.lock, flags);
+
+	return queued;
+}
+
+/*
+ * IB_CM_DREQ_ERROR for a DREQ that could not be allocated or posted is an
+ * event ib_cm generates itself for a cm_id. It's delivered like a
+ * received one: in order with the other events ib_cm queu
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__releases`
- 外部函数：`atomic_add_negative`
- 外部函数：`atomic_inc_and_test`
- 外部函数：`atomic_long_inc`
- 外部函数：`atomic_set`
- 外部函数：`be16_to_cpu`
- 外部函数：`be32_to_cpu`
- 外部函数：`cm_handler`
- 外部函数：`cm_rep_get_qpn`
- 外部函数：`cm_req_get_qp_type`
- 外部函数：`complete`
- 外部函数：`container_of`
- 外部函数：`cpu_to_be16`
- 外部函数：`cpu_to_be32`
- 外部函数：`cpu_to_be64`
- 外部函数：`dev_warn`
- 外部函数：`dev_warn_ratelimited`
- 外部函数：`ib_cancel_mad`
- 外部函数：`ib_create_ah_from_wc`
- 外部函数：`ib_create_send_mad`
- 外部函数：`ib_find_cached_pkey`
- 外部函数：`ib_free_recv_mad`
- 外部函数：`ib_free_send_mad`
- 外部函数：`ib_get_cached_pkey`
- 外部函数：`ib_get_client_data`
- 外部函数：`ib_init_ah_attr_from_path`
- 外部函数：`ib_init_ah_attr_from_wc`
- 外部函数：`ib_is_opa_gid`
- 外部函数：`ib_lid_be16`
- 外部函数：`ib_modify_mad`
- 外部函数：`ib_modify_port`
- 外部函数：`ib_port_register_client_groups`
- 外部函数：`ib_post_send_mad`
- 外部函数：`ib_register_mad_agent`
- 外部函数：`init_completion`
- 外部函数：`kfree`
- 外部函数：`kfree_rcu`
- 外部函数：`kref_get`
- 外部函数：`kref_put`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add_tail`
- 外部函数：`list_del`
- 外部函数：`list_empty`
- 外部函数：`list_entry`
- 外部函数：`lockdep_assert_held`
- 外部函数：`max`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`offsetof`
- 外部函数：`opa_get_lid_from_gid`
- 外部函数：`pr_err_ratelimited`
- 外部函数：`queue_delayed_work`
- 外部函数：`rb_entry`
- 外部函数：`rb_erase`
- 外部函数：`rb_insert_color`
- 外部函数：`rb_link_node`
- 外部函数：`rcu_read_lock`
- 外部函数：`rcu_read_unlock`
- 外部函数：`rdma_ah_read_grh`
- 外部函数：`rdma_cap_ib_cm`
- 外部函数：`rdma_cap_opa_ah`
- 外部函数：`rdma_create_ah`
- 外部函数：`rdma_destroy_ah`
- 外部函数：`rdma_destroy_ah_attr`
- 外部函数：`rdma_find_gid`
- 外部函数：`rdma_move_ah_attr`
- 外部函数：`rdma_protocol_roce`
- 外部函数：`rdma_put_gid_attr`
- 外部函数：`rdma_query_gid`
- 外部函数：`read_lock`
- 外部函数：`read_lock_irqsave`
- 外部函数：`read_unlock`
- 外部函数：`read_unlock_irqrestore`
- 外部函数：`refcount_dec_and_test`
- 外部函数：`refcount_inc`
- 外部函数：`refcount_inc_not_zero`
- 外部函数：`refcount_read`
- 外部函数：`refcount_set`
- 外部函数：`request`
- 外部函数：`sa_conv_gid_to_pathrec_type`
- 外部函数：`sa_conv_pathrec_to_gid_type`
- 外部函数：`sa_path_is_roce`
- 外部函数：`sa_path_set_dlid`
- 外部函数：`sa_path_set_dmac`
- 外部函数：`sa_path_set_slid`
- 外部函数：`spin_lock`
- 外部函数：`spin_lock_init`
- 外部函数：`spin_lock_irq`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock`
- 外部函数：`spin_unlock_irq`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`trace_icm_dreq_unknown_err`
- 外部函数：`trace_icm_handler_err`
- 外部函数：`trace_icm_insert_failed_err`
- 外部函数：`trace_icm_issue_drep`
- 外部函数：`trace_icm_issue_rej`
- 外部函数：`trace_icm_mra_unknown_err`
- 外部函数：`trace_icm_no_listener_err`
- 外部函数：`trace_icm_no_priv_err`
- 外部函数：`trace_icm_rej_unknown_err`
- 外部函数：`trace_icm_remote_no_priv_err`
- 外部函数：`trace_icm_rep_unknown_err`
- 外部函数：`trace_icm_send_drep`
- 外部函数：`trace_icm_send_drep_err`
- 外部函数：`trace_icm_send_dreq`
- 外部函数：`trace_icm_send_dup_rep`
- 外部函数：`trace_icm_send_dup_req`
- 外部函数：`trace_icm_send_rej`
- 外部函数：`trace_icm_send_unknown_rej_err`
- 外部函数：`trace_icm_staleconn_err`
- 外部函数：`wait_for_completion_timeout`
- 外部函数：`xa_alloc_cyclic`
- 外部函数：`xa_erase`
- 外部函数：`xa_load`
- 外部函数：`xa_store`
- 大写宏：`APR`
- 大写宏：`BUILD_BUG_ON`
- 大写宏：`CM_APR_ADDITIONAL_INFORMATION`
- 大写宏：`CM_APR_ADDITIONAL_INFORMATION_LENGTH`
- 大写宏：`CM_APR_AR_STATUS`
- 大写宏：`CM_APR_LOCAL_COMM_ID`
- 大写宏：`CM_APR_PRIVATE_DATA`
- 大写宏：`CM_APR_REMOTE_COMM_ID`
- 大写宏：`CM_ATTR_COUNT`
- 大写宏：`CM_COUNTER_GROUPS`
- 大写宏：`CM_DREP_ATTR_ID`
- 大写宏：`CM_DREP_LOCAL_COMM_ID`
- 大写宏：`CM_DREP_PRIVATE_DATA`
- 大写宏：`CM_DREP_REMOTE_COMM_ID`
- 大写宏：`CM_DREQ_ATTR_ID`
- 大写宏：`CM_DREQ_COUNTER`
- 大写宏：`CM_DREQ_LOCAL_COMM_ID`
- 大写宏：`CM_DREQ_PRIVATE_DATA`
- 大写宏：`CM_DREQ_REMOTE_COMM_ID`
- 大写宏：`CM_DREQ_REMOTE_QPN_EECN`
- 大写宏：`CM_LAP_ALTERNATE_FLOW_LABEL`
- 大写宏：`CM_LAP_ALTERNATE_HOP_LIMIT`
- 大写宏：`CM_LAP_ALTERNATE_LOCAL_ACK_TIMEOUT`
- 大写宏：`CM_LAP_ALTERNATE_LOCAL_PORT_GID`
- 大写宏：`CM_LAP_ALTERNATE_LOCAL_PORT_LID`
- 大写宏：`CM_LAP_ALTERNATE_PACKET_RATE`
- 大写宏：`CM_LAP_ALTERNATE_REMOTE_PORT_GID`
- 大写宏：`CM_LAP_ALTERNATE_REMOTE_PORT_LID`
- 大写宏：`CM_LAP_ALTERNATE_SL`
- 大写宏：`CM_LAP_ALTERNATE_TRAFFIC_CLASS`
- 大写宏：`CM_LAP_COUNTER`
- 大写宏：`CM_LAP_LOCAL_COMM_ID`
- 大写宏：`CM_LAP_PRIVATE_DATA`
- 大写宏：`CM_LAP_REMOTE_COMM_ID`
- 大写宏：`CM_MRA_ATTR_ID`
- 大写宏：`CM_MRA_COUNTER`
- 大写宏：`CM_MRA_LOCAL_COMM_ID`
- 大写宏：`CM_MRA_MESSAGE_MRAED`
- 大写宏：`CM_MRA_PRIVATE_DATA`
- 大写宏：`CM_MRA_REMOTE_COMM_ID`
- 大写宏：`CM_MRA_SERVICE_TIMEOUT`
- 大写宏：`CM_MSG_RESPONSE_OTHER`
- 大写宏：`CM_MSG_RESPONSE_REP`
- 大写宏：`CM_MSG_RESPONSE_REQ`
- 大写宏：`CM_RECV_DUPLICATES`
- 大写宏：`CM_REJ_ARI`
- 大写宏：`CM_REJ_ATTR_ID`
- 大写宏：`CM_REJ_LOCAL_COMM_ID`
- 大写宏：`CM_REJ_MESSAGE_REJECTED`
- 大写宏：`CM_REJ_PRIVATE_DATA`
- 大写宏：`CM_REJ_REASON`
- 大写宏：`CM_REJ_REJECTED_INFO_LENGTH`
- 大写宏：`CM_REJ_REMOTE_COMM_ID`
- 大写宏：`CM_REP_COUNTER`
- 大写宏：`CM_REP_END_TO_END_FLOW_CONTROL`
- 大写宏：`CM_REP_FAILOVER_ACCEPTED`
- 大写宏：`CM_REP_INITIATOR_DEPTH`
- 大写宏：`CM_REP_LOCAL_CA_GUID`
- 大写宏：`CM_REP_LOCAL_COMM_ID`
- 大写宏：`CM_REP_LOCAL_Q_KEY`
- 大写宏：`CM_REP_PRIVATE_DATA`
- 大写宏：`CM_REP_REMOTE_COMM_ID`
- 大写宏：`CM_REP_RESPONDER_RESOURCES`
- 大写宏：`CM_REP_RNR_RETRY_COUNT`
- 大写宏：`CM_REP_SRQ`
- 大写宏：`CM_REP_STARTING_PSN`
- 大写宏：`CM_REP_TARGET_ACK_DELAY`
- 大写宏：`CM_REP_VENDOR_ID_H`
- 大写宏：`CM_REP_VENDOR_ID_L`
- 大写宏：`CM_REP_VENDOR_ID_M`
- 大写宏：`CM_REQ_ALTERNATE_FLOW_LABEL`
- 大写宏：`CM_REQ_ALTERNATE_HOP_LIMIT`
- 大写宏：`CM_REQ_ALTERNATE_LOCAL_ACK_TIMEOUT`
- 大写宏：`CM_REQ_ALTERNATE_LOCAL_PORT_GID`
- 大写宏：`CM_REQ_ALTERNATE_LOCAL_PORT_LID`
- 大写宏：`CM_REQ_ALTERNATE_PACKET_RATE`
- 大写宏：`CM_REQ_ALTERNATE_REMOTE_PORT_GID`
- 大写宏：`CM_REQ_ALTERNATE_REMOTE_PORT_LID`
- 大写宏：`CM_REQ_ALTERNATE_SL`
- 大写宏：`CM_REQ_ALTERNATE_SUBNET_LOCAL`
- 大写宏：`CM_REQ_ALTERNATE_TRAFFIC_CLASS`
- 大写宏：`CM_REQ_ATTR_ID`
- 大写宏：`CM_REQ_COUNTER`
- 大写宏：`CM_REQ_END_TO_END_FLOW_CONTROL`
- 大写宏：`CM_REQ_INITIATOR_DEPTH`
- 大写宏：`CM_REQ_LOCAL_CA_GUID`
- 大写宏：`CM_REQ_LOCAL_CM_RESPONSE_TIMEOUT`
- 大写宏：`CM_REQ_LOCAL_COMM_ID`
- 大写宏：`CM_REQ_LOCAL_QPN`
- 大写宏：`CM_REQ_LOCAL_Q_KEY`
- 大写宏：`CM_REQ_MAX_CM_RETRIES`
- 大写宏：`CM_REQ_PARTITION_KEY`
- 大写宏：`CM_REQ_PATH_PACKET_PAYLOAD_MTU`
- 大写宏：`CM_REQ_PRIMARY_FLOW_LABEL`
- 大写宏：`CM_REQ_PRIMARY_HOP_LIMIT`
- 大写宏：`CM_REQ_PRIMARY_LOCAL_ACK_TIMEOUT`
- 大写宏：`CM_REQ_PRIMARY_LOCAL_PORT_GID`
- 大写宏：`CM_REQ_PRIMARY_LOCAL_PORT_LID`
- 大写宏：`CM_REQ_PRIMARY_PACKET_RATE`
- 大写宏：`CM_REQ_PRIMARY_REMOTE_PORT_GID`
- 大写宏：`CM_REQ_PRIMARY_REMOTE_PORT_LID`
- 大写宏：`CM_REQ_PRIMARY_SL`
- 大写宏：`CM_REQ_PRIMARY_SUBNET_LOCAL`
- 大写宏：`CM_REQ_PRIMARY_TRAFFIC_CLASS`
- 大写宏：`CM_REQ_PRIVATE_DATA`
- 大写宏：`CM_REQ_REMOTE_CM_RESPONSE_TIMEOUT`
- 大写宏：`CM_REQ_RESPONDER_RESOURCES`
- 大写宏：`CM_REQ_RETRY_COUNT`
- 大写宏：`CM_REQ_RNR_RETRY_COUNT`
- 大写宏：`CM_REQ_SERVICE_ID`
- 大写宏：`CM_REQ_SRQ`
- 大写宏：`CM_REQ_STARTING_PSN`
- 大写宏：`CM_REQ_VENDOR_ID`
- 大写宏：`CM_RTU_ATTR_ID`
- 大写宏：`CM_RTU_COUNTER`
- 大写宏：`CM_RTU_LOCAL_COMM_ID`
- 大写宏：`CM_RTU_PRIVATE_DATA`
- 大写宏：`CM_RTU_REMOTE_COMM_ID`
- 大写宏：`CM_SIDR_REP_ADDITIONAL_INFORMATION`
- 大写宏：`CM_SIDR_REP_ADDITIONAL_INFORMATION_LENGTH`
- 大写宏：`CM_SIDR_REP_PRIVATE_DATA`
- 大写宏：`CM_SIDR_REP_QPN`
- 大写宏：`CM_SIDR_REP_Q_KEY`
- 大写宏：`CM_SIDR_REP_REQUESTID`
- 大写宏：`CM_SIDR_REP_STATUS`
- 大写宏：`CM_SIDR_REQ_COUNTER`
- 大写宏：`CM_SIDR_REQ_PARTITION_KEY`
- 大写宏：`CM_SIDR_REQ_PRIVATE_DATA`
- 大写宏：`CM_SIDR_REQ_REQUESTID`
- 大写宏：`CM_SIDR_REQ_SERVICEID`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`ERR_CAST`
- 大写宏：`ERR_PTR`
- 大写宏：`GFP_ATOMIC`
- 大写宏：`GFP_KERNEL`
- 大写宏：`GRH`
- 大写宏：`IBA_GET`
- 大写宏：`IBA_GET_MEM_PTR`
- 大写宏：`IBA_SET`
- 大写宏：`IBA_SET_MEM`
- 大写宏：`IB_CM_APR_RECEIVED`
- 大写宏：`IB_CM_CLASS_VERSION`
- 大写宏：`IB_CM_DREP_PRIVATE_DATA_SIZE`
- 大写宏：`IB_CM_DREP_RECEIVED`
- 大写宏：`IB_CM_DREQ_RCVD`
- 大写宏：`IB_CM_DREQ_RECEIVED`
- 大写宏：`IB_CM_DREQ_SENT`
- 大写宏：`IB_CM_ESTABLISHED`
- 大写宏：`IB_CM_IDLE`
- 大写宏：`IB_CM_LAP_IDLE`
- 大写宏：`IB_CM_LAP_RCVD`
- 大写宏：`IB_CM_LAP_RECEIVED`
- 大写宏：`IB_CM_LAP_SENT`
- 大写宏：`IB_CM_LAP_UNINIT`
- 大写宏：`IB_CM_LISTEN`
- 大写宏：`IB_CM_MRA_LAP_RCVD`
- 大写宏：`IB_CM_MRA_LAP_SENT`
- 大写宏：`IB_CM_MRA_RECEIVED`
- 大写宏：`IB_CM_MRA_REP_RCVD`
- 大写宏：`IB_CM_MRA_REP_SENT`
- 大写宏：`IB_CM_MRA_REQ_RCVD`
- 大写宏：`IB_CM_MRA_REQ_SENT`
- 大写宏：`IB_CM_REJ_ARI_LENGTH`
- 大写宏：`IB_CM_REJ_CONSUMER_DEFINED`
- 大写宏：`IB_CM_REJ_INVALID_ALT_GID`
- 大写宏：`IB_CM_REJ_INVALID_GID`
- 大写宏：`IB_CM_REJ_INVALID_SERVICE_ID`
- 大写宏：`IB_CM_REJ_PRIVATE_DATA_SIZE`
- 大写宏：`IB_CM_REJ_RECEIVED`
- 大写宏：`IB_CM_REJ_STALE_CONN`
- 大写宏：`IB_CM_REJ_TIMEOUT`
- 大写宏：`IB_CM_REP_RCVD`
- 大写宏：`IB_CM_REP_RECEIVED`
- 大写宏：`IB_CM_REP_SENT`
- 大写宏：`IB_CM_REQ_RCVD`
- 大写宏：`IB_CM_REQ_RECEIVED`
- 大写宏：`IB_CM_REQ_SENT`
- 大写宏：`IB_CM_RTU_RECEIVED`
- 大写宏：`IB_CM_SIDR_REP_RECEIVED`
- 大写宏：`IB_CM_SIDR_REQ_RCVD`
- 大写宏：`IB_CM_SIDR_REQ_RECEIVED`
- 大写宏：`IB_CM_SIDR_REQ_SENT`
- 大写宏：`IB_CM_TIMEWAIT`
- 大写宏：`IB_CM_TIMEWAIT_EXIT`
- 大写宏：`IB_CM_USER_ESTABLISHED`
- 大写宏：`IB_LID_PERMISSIVE`
- 大写宏：`IB_MGMT_BASE_VERSION`
- 大写宏：`IB_MGMT_CLASS_CM`
- 大写宏：`IB_MGMT_MAD_DATA`
- 大写宏：`IB_MGMT_MAD_HDR`
- 大写宏：`IB_MGMT_METHOD_SEND`
- 大写宏：`IB_QPT_GSI`
- 大写宏：`IB_QPT_XRC_TGT`
- 大写宏：`IB_SA_EQ`
- 大写宏：`IB_SIDR_REJECT`
- 大写宏：`IB_SIDR_UNSUPPORTED`
- 大写宏：`IDLE`
- 大写宏：`INIT_DELAYED_WORK`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IS_ERR`
- 大写宏：`LAP`
- 大写宏：`MAD`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`RB_CLEAR_NODE`
- 大写宏：`RB_EMPTY_NODE`
- 大写宏：`RDMA_AH_ATTR_TYPE_IB`
- 大写宏：`RDMA_AH_ATTR_TYPE_ROCE`
- 大写宏：`REP`
- 大写宏：`REQ`
- 大写宏：`SA_PATH_REC_TYPE_IB`
- 大写宏：`SA_PATH_REC_TYPE_OPA`
- 大写宏：`SGID`
- 大写宏：`SIDR`
- 大写宏：`SLID`
- 大写宏：`WARN_ON`
- 外部类型：`Alternate`
- 外部类型：`Alternative`
- 外部类型：`Cast`
- 外部类型：`Check`
- 外部类型：`Couldn`
- 外部类型：`Currently`
- 外部类型：`Do`
- 外部类型：`Duplicate`
- 外部类型：`Error`
- 外部类型：`Established`
- 外部类型：`Find`
- 外部类型：`If`
- 外部类型：`MADs`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`Once`
- 外部类型：`Quick`
- 外部类型：`REQs`
- 外部类型：`Received`
- 外部类型：`Record`
- 外部类型：`Refcount`
- 外部类型：`Required`
- 外部类型：`RoCE`
- 外部类型：`See`
- 外部类型：`Since`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Unmatched`
- 外部类型：`Verify`
- 外部类型：`We`
- 外部类型：`atomic_long_t`
- 外部类型：`atomic_t`
- 外部类型：`cm_apr_msg`
- 外部类型：`cm_drep_msg`
- 外部类型：`cm_dreq_msg`
- 外部类型：`cm_id_private`
- 外部类型：`cm_lap_msg`
- 外部类型：`cm_mra_msg`
- 外部类型：`cm_msg_response`
- 外部类型：`cm_rej_msg`
- 外部类型：`cm_rep_msg`
- 外部类型：`cm_req_msg`
- 外部类型：`cm_rtu_msg`
- 外部类型：`cm_sidr_rep_msg`
- 外部类型：`cm_sidr_req_msg`
- 外部类型：`cm_timewait_info`
- 外部类型：`delayed_work`
- 外部类型：`ib_ah`
- 外部类型：`ib_cm_event`
- 外部类型：`ib_cm_id`
- 外部类型：`ib_cm_lap_event_param`
- 外部类型：`ib_cm_rej_event_param`
- 外部类型：`ib_cm_rej_reason`
- 外部类型：`ib_cm_rep_event_param`
- 外部类型：`ib_cm_req_event_param`
- 外部类型：`ib_cm_sidr_rep_event_param`
- 外部类型：`ib_cm_sidr_rep_param`
- 外部类型：`ib_cm_sidr_req_event_param`
- 外部类型：`ib_cm_state`
- 外部类型：`ib_device`
- 外部类型：`ib_gid`
- 外部类型：`ib_gid_attr`
- 外部类型：`ib_global_route`
- 外部类型：`ib_grh`
- 外部类型：`ib_mad_agent`
- 外部类型：`ib_mad_hdr`
- 外部类型：`ib_mad_recv_wc`
- 外部类型：`ib_mad_send_buf`
- 外部类型：`ib_qp_type`
- 外部类型：`ib_wc`
- 外部类型：`kref`
- 外部类型：`list_head`
- 外部类型：`rb_node`
- 外部类型：`rdma_ah_attr`
- 外部类型：`rdma_ucm_ece`
- 外部类型：`rwlock_t`
- 外部类型：`sa_path_rec`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-9ff4d6a0bc` → 本草稿移入 `cases/defect/auto-linux-9ff4d6a0bc/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
