# auto-linux-7ad1508f65

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#64d0b2eb8742862beb59c400a33fafcf924f1165](https://github.com/torvalds/linux/commit/64d0b2eb8742862beb59c400a33fafcf924f1165) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 43 |
| 编译错误数（gcc syntax-only） | 27（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #64d0b2eb8742862beb59c400a33fafcf924f1165 (https://github.com/torvalds/linux/commit/64d0b2eb8742862beb59c400a33fafcf924f1165)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2371；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 64d0b2eb8742862beb59c400a33fafcf924f1165 Merge branch 'wait-tail-only' :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2368,8 +2368,11 @@ static int ep_poll(struct eventpoll *ep, struct epoll_event __user *events,
 		 * important.
 		 */
 		eavail = ep_events_available(ep);
-		if (!eavail)
-			__add_wait_queue_exclusive(&ep->wq, &wait);
+		if (!eavail) {
+			/* Head, for LIFO wakeups; ep->lock serializes ep->wq */
+			wait.flags |= WQ_FLAG_EXCLUSIVE;
+			list_add(&wait.entry, &ep->wq.head);
+		}
 
 		spin_unlock_irq(&ep->lock);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__add_wait_queue_exclusive`
- 外部函数：`ep_get_upwards_depth_proc`
- 外部函数：`epi_clear_ovflist`
- 外部函数：`epi_on_ovflist`
- 外部函数：`list`
- 外部函数：`list_empty_careful`
- 外部函数：`poll`
- 外部函数：`read_seqcount_begin`
- 外部函数：`read_seqcount_retry`
- 外部函数：`spin_unlock_irq`
- 外部函数：`sys_epoll_wait`
- 大写宏：`CONFIG_DEBUG_LOCK_ALLOC`
- 大写宏：`CONFIG_NET_RX_BUSY_POLL`
- 大写宏：`EPOLLWAKEUP`
- 大写宏：`RCU`
- 大写宏：`READ_ONCE`
- 外部类型：`Link`
- 外部类型：`List`
- 外部类型：`Lock`
- 外部类型：`Protect`
- 外部类型：`Ready`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`Wait`
- 外部类型：`epoll_event`
- 外部类型：`epoll_key`
- 外部类型：`file`
- 外部类型：`hlist_head`
- 外部类型：`hlist_node`
- 外部类型：`list_head`
- 外部类型：`mutex`
- 外部类型：`rb_node`
- 外部类型：`rb_root_cached`
- 外部类型：`rcu_head`
- 外部类型：`refcount_t`
- 外部类型：`seqcount_spinlock_t`
- 外部类型：`spinlock_t`
- 外部类型：`user_struct`
- 外部类型：`wait_queue_entry_t`
- 外部类型：`wait_queue_head_t`
- 外部类型：`wakeup_source`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-7ad1508f65` → 本草稿移入 `cases/defect/auto-linux-7ad1508f65/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
