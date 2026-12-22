# auto-linux-d92189bb75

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
| 外部依赖数（dep_count） | 97 |
| 编译错误数（gcc syntax-only） | 113（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c912c0c963de8cfd561de2f7711a06eb3a623f6c (https://github.com/torvalds/linux/commit/c912c0c963de8cfd561de2f7711a06eb3a623f6c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1545；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c912c0c963de8cfd561de2f7711a06eb3a623f6c Merge tag 'for-linus' of git://git.kernel.org/pub/scm/linux/kernel/git/rdma/rdma :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -52,7 +52,6 @@ struct ib_pkey_cache {
 struct ib_update_work {
 	struct work_struct work;
 	struct ib_event event;
-	bool enforce_security;
 };
 
 union ib_gid zgid;
@@ -1383,8 +1382,8 @@ int rdma_read_gid_l2_fields(const struct ib_gid_attr *attr,
 			 * device is vlan device, consider vlan id of
 			 * the lower vlan device for this gid entry.
 			 */
-			netdev_walk_all_lower_dev_rcu(attr->ndev,
-					get_lower_dev_vlan, &priv);
+			netdev_walk_all_lower_dev_rcu(ndev, get_lower_dev_vlan,
+						      &priv);
 		}
 	}
 	rcu_read_unlock();
@@ -1523,28 +1522,36 @@ ib_cache_update(struct ib_device *device, u32 port, bool update_gids,
 	return ret;
 }
 
-static void ib_cache_event_task(struct work_struct *_work)
+static int ib_cache_event_process(struct ib_event *event)
 {
-	struct ib_update_work *work =
-		container_of(_work, struct ib_update_work, work);
 	int ret;
 
 	/* Before distributing the cache update event, first sync
 	 * the cache.
 	 */
-	ret = ib_cache_update(work->event.device, work->event.element.port_num,
-			      work->event.event == IB_EVENT_GID_CHANGE ||
-			      work->event.event == IB_EVENT_CLIENT_REREGISTER,
-			      work->event.event == IB_EVENT_PKEY_CHANGE,
-			      work->enforce_security);
+	ret = ib_cache_update(event->device, event->element.port_num,
+			      event->event == IB_EVENT_GID_CHANGE ||
+			      event->event == IB_EVENT_CLIENT_REREGISTER,
+			      event->event == IB_EVENT_PKEY_CHANGE,
+			      event->event == IB_EVENT_PKEY_CHANGE ||
+			      event->event == IB_EVENT_GID_CHANGE);
 
 	/* GID event is notified already for individual GID entries by
 	 * dispatch_gid_change_event(). Hence, notifiy for rest of the
 	 * events.
 	 */
-	if (!ret && work->event.event != IB_EVENT_GID_CHANGE)
-		ib_dispatch_event_clients(&work->event);
+	if (!ret && event->event != IB_EVENT_GID_CHANGE)
+		ib_dispatch_event_clients(event);
 
+	return ret;
+}
+
+static void ib_cache_event_task(struct work_struct *_work)
+{
+	struct ib_update_work *work =
+		container_of(_work, struct ib_update_work, work);
+
+	ib_cache_event_process(&work->event);
 	kfree(work);
 }
 
@@ -1589,14 +1596,44 @@ void ib_dispatch_event(const struct ib_event *event)
 		INIT_WORK(&work->work, ib_generic_event_task);
 
 	work->event = *event;
-	if (event->event == IB_EVENT_PKEY_CHANGE ||
-	    event->event == IB_EVENT_GID_CHANGE)
-		work->enforce_security = true;
-
 	queue_work(ib_wq, &work->work);
 }
 EXPORT_SYMBOL(ib_dispatch_event);
 
+/**
+ * ib_dispatch_event_sync - Process an asynchronous event before returning
+ * @event: Event to process
+ *
+ * Does in the caller's context what ib_dispatch_event() leaves to a work
+ * item, by the same rules: an event that affects the cache updates it first,
+ * and the registered event handlers are then called, unless that update
+ * failed or the event is a GID change. All of it completes before this
+ * returns, so events a caller passes here one after the other are processed
+ * in that order. They are not ordered against events passed to
+ * ib_dispatch_event().
+ *
+ * Context: Workqueue context, which event handlers are promised, with no
+ * locks held that the cache update or the handlers may take. Not from an
+ * event handler.
+ *
+ * Return: 0, or the error of the cache update.
+ */
+int ib_dispatch_event_sync(const struct ib_event *event)
+{
+	struct ib_event copy = *event;
+
+	might_sleep();
+	lockdep_assert_not_held(&event->device->event_handler_rwsem);
+
+	if (!is_cache_update_event(&copy)) {
+		ib_dispatch_event_clients(&copy);
+		return 0;
+	}
+
+	return ib_cache_event_process(&copy);
+}
+EXPORT_SYMBOL(ib_dispatch_event_sync);
+
 int ib_cache_setup_one(struct ib_device *device)
 {
 	u32 p;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__counted_by`
- 外部函数：`add_gid`
- 外部函数：`be64_to_cpu`
- 外部函数：`call_rcu`
- 外部函数：`container_of`
- 外部函数：`dev_dbg`
- 外部函数：`dev_err`
- 外部函数：`dev_hold`
- 外部函数：`dev_put`
- 外部函数：`dev_warn`
- 外部函数：`dispatch_gid_change_event`
- 外部函数：`failed`
- 外部函数：`free_gid_entry_locked`
- 外部函数：`ib_device_get_netdev`
- 外部函数：`ib_dispatch_event_clients`
- 外部函数：`ib_port_state_to_str`
- 外部函数：`ib_query_pkey`
- 外部函数：`ib_query_port`
- 外部函数：`ib_security_cache_change`
- 外部函数：`ibdev_info`
- 外部函数：`is_vlan_dev`
- 外部函数：`kfree`
- 外部函数：`kmalloc_flex`
- 外部函数：`kmalloc_obj`
- 外部函数：`kref_init`
- 外部函数：`kref_put`
- 外部函数：`kzalloc_obj`
- 外部函数：`lockdep_assert_held`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`netdev_walk_all_lower_dev_rcu`
- 外部函数：`query_gid`
- 外部函数：`queue_work`
- 外部函数：`rcu_assign_pointer`
- 外部函数：`rcu_dereference_protected`
- 外部函数：`rcu_read_unlock`
- 外部函数：`rdma_cap_roce_gid_table`
- 外部函数：`rdma_is_port_valid`
- 外部函数：`rdma_protocol_iwarp`
- 外部函数：`rdma_protocol_roce`
- 外部函数：`vlan_dev_vlan_id`
- 外部函数：`write_lock_irq`
- 外部函数：`write_unlock_irq`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`EXPORT_SYMBOL`
- 大写宏：`GFP_ATOMIC`
- 大写宏：`GID`
- 大写宏：`GID_TABLE_ENTRY_INVALID`
- 大写宏：`GID_TABLE_ENTRY_PENDING_DEL`
- 大写宏：`GID_TABLE_ENTRY_VALID`
- 大写宏：`HCA`
- 大写宏：`IB_EVENT_CLIENT_REREGISTER`
- 大写宏：`IB_EVENT_GID_CHANGE`
- 大写宏：`IB_EVENT_LID_CHANGE`
- 大写宏：`IB_EVENT_PKEY_CHANGE`
- 大写宏：`IB_EVENT_PORT_ACTIVE`
- 大写宏：`IB_EVENT_PORT_ERR`
- 大写宏：`IB_PORT_NOP`
- 大写宏：`INIT_WORK`
- 大写宏：`NULL`
- 大写宏：`RCU_INIT_POINTER`
- 大写宏：`WARN_ON`
- 外部类型：`All`
- 外部类型：`Any`
- 外部类型：`At`
- 外部类型：`Before`
- 外部类型：`Convert`
- 外部类型：`Delete`
- 外部类型：`Find`
- 外部类型：`For`
- 外部类型：`GIDs`
- 外部类型：`Hence`
- 外部类型：`In`
- 外部类型：`Indicates`
- 外部类型：`Invalidate`
- 外部类型：`Link`
- 外部类型：`Port`
- 外部类型：`Readers`
- 外部类型：`RoCE`
- 外部类型：`So`
- 外部类型：`Some`
- 外部类型：`Store`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Write`
- 外部类型：`ib_device`
- 外部类型：`ib_event`
- 外部类型：`ib_gid`
- 外部类型：`ib_gid_attr`
- 外部类型：`ib_port_attr`
- 外部类型：`kref`
- 外部类型：`mutex`
- 外部类型：`net_device`
- 外部类型：`netdev_nested_priv`
- 外部类型：`rcu_head`
- 外部类型：`rwlock_t`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-d92189bb75` → 本草稿移入 `cases/defect/auto-linux-d92189bb75/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
