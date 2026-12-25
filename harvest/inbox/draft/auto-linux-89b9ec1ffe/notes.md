# auto-linux-89b9ec1ffe

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#902b6b938e50b59e47d86d701f9ad36f24d57a48](https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 31 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #902b6b938e50b59e47d86d701f9ad36f24d57a48 (https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 32；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 902b6b938e50b59e47d86d701f9ad36f24d57a48 Merge tag 'for-7.5/io_uring-20261221' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1,4 +1,6 @@
 /* SPDX-License-Identifier: GPL-2.0 */
+#include <linux/hrtimer.h>
+
 #include "io_uring.h"
 #include "wait.h"
 #include "loop.h"
@@ -19,6 +21,10 @@ static inline void io_loop_wait_finish(struct io_ring_ctx *ctx)
 static void io_loop_wait(struct io_ring_ctx *ctx, struct iou_loop_params *lp,
 			 unsigned nr_wait)
 {
+	clockid_t clockid = ctx->clockid;
+	ktime_t expires;
+	int ret = -EINTR;
+
 	io_cq_wait_arm(ctx, nr_wait);
 
 	if (unlikely(io_local_work_pending(ctx) ||
@@ -28,10 +34,26 @@ static void io_loop_wait(struct io_ring_ctx *ctx, struct iou_loop_params *lp,
 		return;
 	}
 
+	if (lp->timeout_ns) {
+		expires = ns_to_ktime(min_t(u64, lp->timeout_ns, KTIME_MAX));
+		if (ktime_compare(io_get_time(ctx), expires) >= 0) {
+			io_loop_wait_finish(ctx);
+			lp->wait_res = -ETIME;
+			return;
+		}
+	}
+
 	mutex_unlock(&ctx->uring_lock);
-	schedule();
+	if (lp->timeout_ns)
+		ret = schedule_hrtimeout_range_clock(&expires, 0,
+						     HRTIMER_MODE_ABS, clockid);
+	else
+		schedule();
 	io_loop_wait_finish(ctx);
 	mutex_lock(&ctx->uring_lock);
+
+	if (!ret)
+		lp->wait_res = -ETIME;
 }
 
 static int __io_run_loop(struct io_ring_ctx *ctx)
@@ -50,6 +72,10 @@ static int __io_run_loop(struct io_ring_ctx *ctx)
 		if (step_res != IOU_LOOP_CONTINUE)
 			return -EINVAL;
 
+		if (unlikely(lp.flags & ~IOU_LOOP_F_MASK))
+			return -EINVAL;
+
+		lp.wait_res = 0;
 		nr_wait = io_loop_nr_cqes(ctx, &lp);
 		if (nr_wait > 0)
 			io_loop_wait(ctx, &lp, nr_wait);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__set_current_state`
- 外部函数：`atomic_set`
- 外部函数：`io_cq_wait_arm`
- 外部函数：`io_cqring_overflow_flush_locked`
- 外部函数：`io_local_work_pending`
- 外部函数：`io_loop_mangle_ctx`
- 外部函数：`io_run_local_work_locked`
- 外部函数：`io_run_task_work`
- 外部函数：`loop_step`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`schedule`
- 外部函数：`task_sigpending`
- 外部函数：`task_work_pending`
- 外部函数：`unlikely`
- 大写宏：`BIT`
- 大写宏：`EFAULT`
- 大写宏：`EINTR`
- 大写宏：`EINVAL`
- 大写宏：`GPL`
- 大写宏：`IOU_LOOP_CONTINUE`
- 大写宏：`IOU_LOOP_STOP`
- 大写宏：`IO_CHECK_CQ_OVERFLOW_BIT`
- 大写宏：`IO_CQ_WAKE_INIT`
- 大写宏：`READ_ONCE`
- 大写宏：`SPDX`
- 大写宏：`TASK_RUNNING`
- 外部类型：`Identifier`
- 外部类型：`License`
- 外部类型：`io_ring_ctx`
- 外部类型：`iou_loop_params`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-89b9ec1ffe` → 本草稿移入 `cases/defect/auto-linux-89b9ec1ffe/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
