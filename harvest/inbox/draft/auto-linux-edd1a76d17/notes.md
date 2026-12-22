# auto-linux-edd1a76d17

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
| 外部依赖数（dep_count） | 72 |
| 编译错误数（gcc syntax-only） | 104（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c912c0c963de8cfd561de2f7711a06eb3a623f6c (https://github.com/torvalds/linux/commit/c912c0c963de8cfd561de2f7711a06eb3a623f6c)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 4831；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c912c0c963de8cfd561de2f7711a06eb3a623f6c Merge tag 'for-linus' of git://git.kernel.org/pub/scm/linux/kernel/git/rdma/rdma :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1921,10 +1921,8 @@ static inline u8 cma_user_data_offset(struct rdma_id_private *id_priv)
 
 static void cma_cancel_route(struct rdma_id_private *id_priv)
 {
-	if (rdma_cap_ib_sa(id_priv->id.device, id_priv->id.port_num)) {
-		if (id_priv->query)
-			ib_sa_cancel_query(id_priv->query_id, id_priv->query);
-	}
+	if (id_priv->query)
+		ib_sa_cancel_query(id_priv->query_id, id_priv->query);
 }
 
 static void _cma_cancel_listens(struct rdma_id_private *id_priv)
@@ -4823,29 +4821,6 @@ int rdma_reject(struct rdma_cm_id *id, const void *private_data,
 }
 EXPORT_SYMBOL(rdma_reject);
 
-static int cma_force_disconnect(struct rdma_id_private *id_priv)
-{
-	struct cma_work *work;
-
-	work = kzalloc_obj(*work);
-	if (!work)
-		return -ENOMEM;
-
-	INIT_WORK(&work->work, cma_work_handler);
-	work->old_state = RDMA_CM_CONNECT;
-	work->new_state = RDMA_CM_DISCONNECT;
-	work->event.event = RDMA_CM_EVENT_DISCONNECTED;
-	work->event.status = -ECONNABORTED;
-
-	cma_id_get(id_priv);
-	work->id = id_priv;
-
-	trace_cm_force_disconnect(id_priv);
-
-	queue_work(cma_wq, &work->work);
-	return 0;
-}
-
 int rdma_disconnect(struct rdma_cm_id *id)
 {
 	struct rdma_id_private *id_priv;
@@ -4861,15 +4836,12 @@ int rdma_disconnect(struct rdma_cm_id *id)
 			goto out;
 		/* Initiate or respond to a disconnect. */
 		trace_cm_disconnect(id_priv);
-		if (!ib_send_cm_dreq(id_priv->cm_id.ib, NULL, 0)) {
+		if (ib_send_cm_dreq(id_priv->cm_id.ib, NULL, 0)) {
+			if (!ib_send_cm_drep(id_priv->cm_id.ib, NULL, 0))
+				trace_cm_sent_drep(id_priv);
+		} else {
 			trace_cm_sent_dreq(id_priv);
-			goto out;
-		}
-		if (!ib_send_cm_drep(id_priv->cm_id.ib, NULL, 0)) {
-			trace_cm_sent_drep(id_priv);
-			goto out;
 		}
-		ret = cma_force_disconnect(id_priv);
 	} else if (rdma_cap_iw_cm(id->device, id->port_num)) {
 		ret = iw_cm_disconnect(id_priv->cm_id.iw, 0);
 	} else
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`be32_to_cpu`
- 外部函数：`complete`
- 外部函数：`container_of`
- 外部函数：`destroy_id_handler_unlock`
- 外部函数：`event_handler`
- 外部函数：`ib_addr_get_mgid`
- 外部函数：`ib_sa_cancel_query`
- 外部函数：`ib_sa_get_mcmember_rec`
- 外部函数：`ib_send_cm_rej`
- 外部函数：`ib_send_cm_sidr_rep`
- 外部函数：`iw_cm_reject`
- 外部函数：`kfree`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_del_init`
- 外部函数：`list_empty`
- 外部函数：`list_first_entry`
- 外部函数：`lockdep_assert_held`
- 外部函数：`memset`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`rdma_cap_ib_cm`
- 外部函数：`rdma_cap_ib_sa`
- 外部函数：`rdma_cap_iw_cm`
- 外部函数：`rdma_destroy_ah_attr`
- 外部函数：`refcount_dec_and_test`
- 外部函数：`refcount_inc`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`trace_cm_event_done`
- 外部函数：`trace_cm_event_handler`
- 外部函数：`trace_cm_send_rej`
- 外部函数：`trace_cm_send_sidr_rep`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`ENOSYS`
- 大写宏：`EXPORT_SYMBOL`
- 大写宏：`FSM`
- 大写宏：`IB_QPT_UD`
- 大写宏：`IB_SIDR_REJECT`
- 大写宏：`IB_SIDR_SUCCESS`
- 大写宏：`NULL`
- 大写宏：`RDMA_CM_CONNECT`
- 大写宏：`RDMA_CM_DESTROYING`
- 大写宏：`RDMA_CM_DEVICE_REMOVAL`
- 大写宏：`RDMA_CM_EVENT_MULTICAST_JOIN`
- 大写宏：`RDMA_PS_IB`
- 大写宏：`RDMA_PS_IPOIB`
- 大写宏：`RDMA_PS_UDP`
- 大写宏：`RDMA_UDP_QKEY`
- 大写宏：`READ_ONCE`
- 外部类型：`Remove`
- 外部类型：`State`
- 外部类型：`The`
- 外部类型：`ib_cm_sidr_rep_param`
- 外部类型：`ib_cm_sidr_status`
- 外部类型：`ib_sa_mcmember_rec`
- 外部类型：`rdma_cm_event`
- 外部类型：`rdma_cm_id`
- 外部类型：`rdma_cm_state`
- 外部类型：`rdma_id_private`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-edd1a76d17` → 本草稿移入 `cases/defect/auto-linux-edd1a76d17/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
