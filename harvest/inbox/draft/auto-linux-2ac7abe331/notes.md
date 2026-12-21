# auto-linux-2ac7abe331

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
| 外部依赖数（dep_count） | 76 |
| 编译错误数（gcc syntax-only） | 141（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #64d0b2eb8742862beb59c400a33fafcf924f1165 (https://github.com/torvalds/linux/commit/64d0b2eb8742862beb59c400a33fafcf924f1165)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2767；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 64d0b2eb8742862beb59c400a33fafcf924f1165 Merge branch 'wait-tail-only' :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2764,7 +2764,7 @@ iocg_handle_over_budget(struct rq_qos *rqos, struct ioc_gq *iocg,
 	wait->abs_cost = abs_cost;
 	wait->committed = false; /* will be set true by waker */
 
-	__add_wait_queue_entry_tail(&iocg->waitq, &wait->wait);
+	__add_wait_queue(&iocg->waitq, &wait->wait);
 	iocg_kick_waitq(iocg, ioc_locked, now);
 	return action_wait;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__add_wait_queue_entry_tail`
- 外部函数：`__wake_up_locked_key`
- 外部函数：`abs`
- 外部函数：`atomic64_add`
- 外部函数：`atomic64_read`
- 外部函数：`atomic64_set`
- 外部函数：`atomic_inc`
- 外部函数：`atomic_read`
- 外部函数：`blkcg_clear_delay`
- 外部函数：`blkcg_set_delay`
- 外部函数：`div64_s64`
- 外部函数：`div64_u64`
- 外部函数：`div_u64`
- 外部函数：`hrtimer_get_softexpires`
- 外部函数：`hrtimer_is_queued`
- 外部函数：`hrtimer_start_range_ns`
- 外部函数：`ktime_to_ns`
- 外部函数：`list_empty`
- 外部函数：`lockdep_assert_held`
- 外部函数：`max_t`
- 外部函数：`min`
- 外部函数：`min_t`
- 外部函数：`ns_to_ktime`
- 外部函数：`pd_to_blkg`
- 外部函数：`smp_rmb`
- 外部函数：`smp_wmb`
- 外部函数：`time_before64`
- 外部函数：`waitqueue_active`
- 大写宏：`BITS_PER_LONG`
- 大写宏：`CPU`
- 大写宏：`DIV64_U64_ROUND_UP`
- 大写宏：`FIELD_GET`
- 大写宏：`FIELD_PREP`
- 大写宏：`GENMASK_ULL`
- 大写宏：`HRTIMER_MODE_ABS`
- 大写宏：`MAX_DELAY`
- 大写宏：`MAX_DELAY_THR_PCT`
- 大写宏：`MIN_DELAY`
- 大写宏：`MIN_DELAY_THR_PCT`
- 大写宏：`NSEC_PER_USEC`
- 大写宏：`NULL`
- 大写宏：`READ_ONCE`
- 大写宏：`TASK_NORMAL`
- 大写宏：`USEC_PER_SEC`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WEIGHT_ONE`
- 外部类型：`An`
- 外部类型：`As`
- 外部类型：`Check`
- 外部类型：`Debt`
- 外部类型：`Donation`
- 外部类型：`For`
- 外部类型：`Generation`
- 外部类型：`However`
- 外部类型：`IOs`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`Make`
- 外部类型：`No`
- 外部类型：`Paired`
- 外部类型：`Parent`
- 外部类型：`Publish`
- 外部类型：`Shouldn`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`Wake`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`atomic64_t`
- 外部类型：`blkcg_gq`
- 外部类型：`blkg_policy_data`
- 外部类型：`hrtimer`
- 外部类型：`ioc`
- 外部类型：`list_head`
- 外部类型：`local64_t`
- 外部类型：`sector_t`
- 外部类型：`wait_queue_head`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2ac7abe331` → 本草稿移入 `cases/defect/auto-linux-2ac7abe331/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
