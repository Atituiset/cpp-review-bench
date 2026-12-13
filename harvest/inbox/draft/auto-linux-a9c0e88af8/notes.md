# auto-linux-a9c0e88af8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#4fa83c0b9e5f92462c01baa12a382bb9da289bbd](https://github.com/torvalds/linux/commit/4fa83c0b9e5f92462c01baa12a382bb9da289bbd) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-13 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 67 |
| 编译错误数（gcc syntax-only） | 134（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4fa83c0b9e5f92462c01baa12a382bb9da289bbd (https://github.com/torvalds/linux/commit/4fa83c0b9e5f92462c01baa12a382bb9da289bbd)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2879；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4fa83c0b9e5f92462c01baa12a382bb9da289bbd kprobes: Clear KPROBE_FLAG_DISABLED in enable_kprobe() when disarmed :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -873,6 +873,24 @@ static void kick_kprobe_optimizer(void)
 		wake_up(&kprobe_optimizer_wait);
 }
 
+static inline void flush_unoptimizing_kprobes(void)
+{
+	struct optprobe_generation *cur = &optprobe_gens[optprobe_cur_gen];
+
+	lockdep_assert_held(&kprobe_mutex);
+
+	if (list_empty(&cur->unoptimizing_list))
+		return;
+
+	scoped_guard(cpus_read_lock) {
+		guard(mutex)(&text_mutex);
+		do_unoptimize_kprobes(&cur->unoptimizing_list,
+				      &cur->freeing_list,
+				      &cur->cooling_list);
+	}
+	kick_kprobe_optimizer();
+}
+
 static void wait_for_kprobe_optimizer_locked(void)
 {
 	lockdep_assert_held(&kprobe_mutex);
@@ -1439,6 +1457,11 @@ static void __init init_optprobe(void)
 #define wait_for_kprobe_optimizer_locked()			\
 	lockdep_assert_held(&kprobe_mutex)
 
+static inline void flush_unoptimizing_kprobes(void)
+{
+	lockdep_assert_held(&kprobe_mutex);
+}
+
 static inline bool unoptimize_kprobe(struct kprobe *p, bool force)
 {
 	return false;
@@ -2073,6 +2096,13 @@ static int __register_kprobe(struct kprobe *p)
 
 	guard(mutex)(&kprobe_mutex);
 
+	/*
+	 * When globally disarmed, wait for pending optprobe cooling/freeing
+	 * Tasks RCU grace periods before looking up or enabling any probe.
+	 */
+	if (unlikely(kprobes_all_disarmed))
+		wait_for_kprobe_optimizer_locked();
+
 	old_p = get_kprobe(p->addr);
 	if (old_p)
 		/* Since this may unoptimize 'old_p', locking 'text_mutex'. */
@@ -2864,6 +2894,13 @@ int enable_kprobe(struct kprobe *kp)
 
 	guard(mutex)(&kprobe_mutex);
 
+	/*
+	 * When globally disarmed, wait for pending optprobe cooling/freeing
+	 * Tasks RCU grace periods before clearing KPROBE_FLAG_DISABLED.
+	 */
+	if (unlikely(kprobes_all_disarmed))
+		wait_for_kprobe_optimizer_locked();
+
 	/* Check whether specified probe is valid. */
 	p = __get_valid_kprobe(kp);
 	if (unlikely(p == NULL))
@@ -2876,13 +2913,15 @@ int enable_kprobe(struct kprobe *kp)
 	if (p != kp)
 		kp->flags &= ~KPROBE_FLAG_DISABLED;
 
-	if (!kprobes_all_disarmed && kprobe_disabled(p)) {
+	if (kprobe_disabled(p)) {
 		p->flags &= ~KPROBE_FLAG_DISABLED;
-		ret = arm_kprobe(p);
-		if (ret) {
-			p->flags |= KPROBE_FLAG_DISABLED;
-			if (p != kp)
-				kp->flags |= KPROBE_FLAG_DISABLED;
+		if (!kprobes_all_disarmed) {
+			ret = arm_kprobe(p);
+			if (ret) {
+				p->flags |= KPROBE_FLAG_DISABLED;
+				if (p != kp)
+					kp->flags |= KPROBE_FLAG_DISABLED;
+			}
 		}
 	}
 	return ret;
@@ -3405,6 +3444,17 @@ static int disarm_all_kprobes(void)
 		}
 	}
 
+	/*
+	 * Synchronously unoptimize and disarm any disabled or unused probes
+	 * still queued on unoptimizing_list, then drain in-flight non-optprobe
+	 * handlers with synchronize_rcu(). Optprobe Tasks RCU grace periods
+	 * are drained asynchronously via wait_for_kprobe_optimizer_locked()
+	 * without holding kprobe_mutex, while enable_kprobe() and
+	 * __register_kprobe() wait for it before clearing KPROBE_FLAG_DISABLED.
+	 */
+	flush_unoptimizing_kprobes();
+	synchronize_rcu();
+
 	if (errors)
 		pr_warn("Kprobes globally disabled, but failed to disable %d out of %d probes. Please check which kprobes are kept enabled via debugfs.\n",
 			errors, total);
@@ -3416,8 +3466,12 @@ static int disarm_all_kprobes(void)
 	return ret;
 }
 
+static DEFINE_MUTEX(kprobes_enabled_mutex);
+
 static int kprobes_enabled_set(void *data, u64 val)
 {
+	guard(mutex)(&kprobes_enabled_mutex);
+
 	if (val)
 		return arm_all_kprobes();
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__this_cpu_write`
- 外部函数：`arch_arm_kprobe`
- 外部函数：`arch_disarm_kprobe`
- 外部函数：`arch_trampoline_kprobe`
- 外部函数：`arch_unoptimize_kprobe`
- 外部函数：`atomic_cmpxchg`
- 外部函数：`container_of`
- 外部函数：`down`
- 外部函数：`ftrace_set_filter_ip`
- 外部函数：`guard`
- 外部函数：`hash_ptr`
- 外部函数：`hlist_del_init_rcu`
- 外部函数：`kprobe_disabled`
- 外部函数：`kprobe_disarmed`
- 外部函数：`kprobe_ftrace`
- 外部函数：`kprobe_gone`
- 外部函数：`kprobe_optimized`
- 外部函数：`likely`
- 外部函数：`list_add`
- 外部函数：`list_empty`
- 外部函数：`list_move`
- 外部函数：`lockdep_assert_cpus_held`
- 外部函数：`lockdep_assert_held`
- 外部函数：`lockdep_is_held`
- 外部函数：`optimize_kprobe`
- 外部函数：`pr_info`
- 外部函数：`pr_warn`
- 外部函数：`pre_handler`
- 外部函数：`register_ftrace_function`
- 外部函数：`setup_detour_execution`
- 外部函数：`unlikely`
- 外部函数：`wake_up`
- 大写宏：`KPROBE_FLAG_DISABLED`
- 大写宏：`KPROBE_FLAG_OPTIMIZED`
- 大写宏：`NULL`
- 大写宏：`OPTIMIZER_ST_IDLE`
- 大写宏：`OPTIMIZER_ST_KICKED`
- 大写宏：`RCU`
- 外部类型：`Already`
- 外部类型：`Arm`
- 外部类型：`Arming`
- 外部类型：`At`
- 外部类型：`Because`
- 外部类型：`Check`
- 外部类型：`Dequeue`
- 外部类型：`Disarm`
- 外部类型：`Forcibly`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Kprobes`
- 外部类型：`Move`
- 外部类型：`Optimized`
- 外部类型：`Please`
- 外部类型：`Probes`
- 外部类型：`Queued`
- 外部类型：`Since`
- 外部类型：`Tasks`
- 外部类型：`This`
- 外部类型：`True`
- 外部类型：`Unused`
- 外部类型：`ftrace_ops`
- 外部类型：`hlist_head`
- 外部类型：`kprobe`
- 外部类型：`kprobe_opcode_t`
- 外部类型：`list_head`
- 外部类型：`optimized_kprobe`
- 外部类型：`pt_regs`
- 外部类型：`rcu_head`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-a9c0e88af8` → 本草稿移入 `cases/defect/auto-linux-a9c0e88af8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
