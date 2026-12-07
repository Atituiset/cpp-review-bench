# auto-linux-0e44e9be5c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#530b1298053f061019cf07dc73e77ddd1448e96d](https://github.com/torvalds/linux/commit/530b1298053f061019cf07dc73e77ddd1448e96d) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 44 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #530b1298053f061019cf07dc73e77ddd1448e96d (https://github.com/torvalds/linux/commit/530b1298053f061019cf07dc73e77ddd1448e96d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 6327；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 530b1298053f061019cf07dc73e77ddd1448e96d Merge tag 'trace-v7.4-rc5' of git://git.kernel.org/pub/scm/linux/kernel/git/trace/linux-trace :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -22,6 +22,7 @@
 #include <linux/kthread.h>	/* for self test */
 #include <linux/module.h>
 #include <linux/percpu.h>
+#include <linux/panic.h>
 #include <linux/mutex.h>
 #include <linux/delay.h>
 #include <linux/slab.h>
@@ -6324,7 +6325,7 @@ EXPORT_SYMBOL_GPL(ring_buffer_iter_peek);
 
 static inline bool rb_reader_lock(struct ring_buffer_per_cpu *cpu_buffer)
 {
-	if (likely(!in_nmi())) {
+	if (likely(!in_nmi() && !panic_on_this_cpu())) {
 		raw_spin_lock(&cpu_buffer->reader_lock);
 		return true;
 	}
@@ -6929,14 +6930,19 @@ int ring_buffer_poll_remote(struct trace_buffer *buffer, int cpu)
 	struct ring_buffer_per_cpu *cpu_buffer;
 
 	if (cpu != RING_BUFFER_ALL_CPUS) {
+		bool wakeup;
+
 		if (!cpumask_test_cpu(cpu, buffer->cpumask))
 			return -EINVAL;
 
 		cpu_buffer = buffer->buffers[cpu];
 
-		guard(raw_spinlock)(&cpu_buffer->reader_lock);
-		rb_read_remote_meta_page(cpu_buffer);
-		if (rb_num_of_entries(cpu_buffer))
+		scoped_guard(raw_spinlock_irqsave, &cpu_buffer->reader_lock) {
+			rb_read_remote_meta_page(cpu_buffer);
+			wakeup = rb_num_of_entries(cpu_buffer);
+		}
+
+		if (wakeup)
 			rb_wakeups(buffer, cpu_buffer);
 
 		return 0;
@@ -6951,7 +6957,7 @@ int ring_buffer_poll_remote(struct trace_buffer *buffer, int cpu)
 	for_each_buffer_cpu(buffer, cpu) {
 		cpu_buffer = buffer->buffers[cpu];
 
-		guard(raw_spinlock)(&cpu_buffer->reader_lock);
+		guard(raw_spinlock_irqsave)(&cpu_buffer->reader_lock);
 		rb_read_remote_meta_page(cpu_buffer);
 	}
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cpumask_test_cpu`
- 外部函数：`guard`
- 外部函数：`housekeeping_any_cpu`
- 外部函数：`in_nmi`
- 外部函数：`irq_work_queue`
- 外部函数：`irq_work_queue_on`
- 外部函数：`likely`
- 外部函数：`local_read`
- 外部函数：`local_set`
- 外部函数：`raw_spin_lock`
- 外部函数：`u64`
- 外部函数：`unlikely`
- 大写宏：`CONFIG_RING_BUFFER_PERSISTENT_INJECT`
- 大写宏：`CPU`
- 大写宏：`EINVAL`
- 大写宏：`HK_TYPE_KERNEL_NOISE`
- 大写宏：`NMI`
- 大写宏：`READ_ONCE`
- 大写宏：`RING_BUFFER_ALL_CPUS`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`Actual`
- 外部类型：`Add`
- 外部类型：`If`
- 外部类型：`Mapped`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`arch_spinlock_t`
- 外部类型：`atomic_t`
- 外部类型：`buffer_data_page`
- 外部类型：`completion`
- 外部类型：`cpumask_var_t`
- 外部类型：`hlist_node`
- 外部类型：`irq_work`
- 外部类型：`list_head`
- 外部类型：`local64_t`
- 外部类型：`local_t`
- 外部类型：`lock_class_key`
- 外部类型：`mutex`
- 外部类型：`notifier_block`
- 外部类型：`raw_spinlock_t`
- 外部类型：`ring_buffer_remote`
- 外部类型：`size_t`
- 外部类型：`trace_buffer_meta`
- 外部类型：`wait_queue_head_t`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-0e44e9be5c` → 本草稿移入 `cases/defect/auto-linux-0e44e9be5c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
