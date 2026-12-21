# auto-linux-b522c5e0d5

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
| 外部依赖数（dep_count） | 37 |
| 编译错误数（gcc syntax-only） | 49（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #64d0b2eb8742862beb59c400a33fafcf924f1165 (https://github.com/torvalds/linux/commit/64d0b2eb8742862beb59c400a33fafcf924f1165)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 385；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 64d0b2eb8742862beb59c400a33fafcf924f1165 Merge branch 'wait-tail-only' :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -382,7 +382,7 @@ static int __i915_sw_fence_await_sw_fence(struct i915_sw_fence *fence,
 
 	spin_lock_irqsave(&signaler->wait.lock, flags);
 	if (likely(!i915_sw_fence_done(signaler))) {
-		__add_wait_queue_entry_tail(&signaler->wait, wq);
+		__add_wait_queue(&signaler->wait, wq);
 		pending = 1;
 	} else {
 		i915_sw_fence_wake(wq, 0, signaler->error, NULL);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__add_wait_queue_entry_tail`
- 外部函数：`atomic_dec_and_test`
- 外部函数：`atomic_set_release`
- 外部函数：`debug_fence_set_state`
- 外部函数：`debug_object_active_state`
- 外部函数：`debug_object_assert_init`
- 外部函数：`debug_object_deactivate`
- 外部函数：`debug_object_destroy`
- 外部函数：`fn`
- 外部函数：`func`
- 外部函数：`i915_sw_fence_done`
- 外部函数：`i915_sw_fence_set_error_once`
- 外部函数：`kfree`
- 外部函数：`likely`
- 外部函数：`list_del`
- 外部函数：`list_empty`
- 外部函数：`list_move_tail`
- 外部函数：`list_splice_tail_init`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_lock_irqsave_nested`
- 外部函数：`spin_unlock_irqrestore`
- 大写宏：`BIT`
- 大写宏：`BITS_PER_TYPE`
- 大写宏：`DEBUG_FENCE_IDLE`
- 大写宏：`DEBUG_FENCE_NOTIFY`
- 大写宏：`FENCE_COMPLETE`
- 大写宏：`FENCE_FREE`
- 大写宏：`LIST_HEAD`
- 大写宏：`NOTIFY_DONE`
- 大写宏：`NULL`
- 大写宏：`TASK_NORMAL`
- 外部类型：`To`
- 外部类型：`i915_sw_fence`
- 外部类型：`i915_sw_fence_notify`
- 外部类型：`list_head`
- 外部类型：`wait_queue_entry`
- 外部类型：`wait_queue_entry_t`
- 外部类型：`wait_queue_head_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-b522c5e0d5` → 本草稿移入 `cases/defect/auto-linux-b522c5e0d5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
