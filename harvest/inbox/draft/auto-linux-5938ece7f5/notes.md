# auto-linux-5938ece7f5

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#945795c627313ecb805efe6d7cfce35ecfd65787](https://github.com/torvalds/linux/commit/945795c627313ecb805efe6d7cfce35ecfd65787) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 91 |
| 编译错误数（gcc syntax-only） | 41（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #945795c627313ecb805efe6d7cfce35ecfd65787 (https://github.com/torvalds/linux/commit/945795c627313ecb805efe6d7cfce35ecfd65787)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 204；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 945795c627313ecb805efe6d7cfce35ecfd65787 Merge tag 'sched-urgent-2026-11-29' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -196,12 +196,13 @@ __read_mostly int scheduler_running;
 DEFINE_STATIC_KEY_FALSE(__sched_core_enabled);
 
 /* kernel prio, less is more */
-static inline int __task_prio(const struct task_struct *p)
+static inline int __task_prio(const struct task_struct *p,
+			      const struct sched_dl_entity *dl_server)
 {
 	if (p->sched_class == &stop_sched_class) /* trumps deadline */
 		return -2;
 
-	if (p->dl_server)
+	if (dl_server)
 		return -1; /* deadline */
 
 	if (rt_or_dl_prio(p->prio))
@@ -223,12 +224,19 @@ static inline int __task_prio(const struct task_struct *p)
  * ge(a,b) := !l(a,b)
  */
 
-/* real prio, less is less */
-static inline bool prio_less(const struct task_struct *a,
-			     const struct task_struct *b, bool in_fi)
+/*
+ * real prio, less is less
+ *
+ * @a_dl_server and @b_dl_server are the DL servers @a and @b run on
+ * behalf of, if any.
+ */
+static inline bool __prio_less(const struct task_struct *a,
+			       const struct sched_dl_entity *a_dl_server,
+			       const struct task_struct *b,
+			       const struct sched_dl_entity *b_dl_server,
+			       bool in_fi)
 {
-
-	int pa = __task_prio(a), pb = __task_prio(b);
+	int pa = __task_prio(a, a_dl_server), pb = __task_prio(b, b_dl_server);
 
 	if (-pa < -pb)
 		return true;
@@ -239,18 +247,13 @@ static inline bool prio_less(const struct task_struct *a,
 	if (pa == -1) { /* dl_prio() doesn't work because of stop_class above */
 		const struct sched_dl_entity *a_dl, *b_dl;
 
-		a_dl = &a->dl;
 		/*
-		 * Since,'a' and 'b' can be CFS tasks served by DL server,
+		 * Since 'a' and 'b' can be tasks served by a DL server,
 		 * __task_prio() can return -1 (for DL) even for those. In that
 		 * case, get to the dl_server's DL entity.
 		 */
-		if (a->dl_server)
-			a_dl = a->dl_server;
-
-		b_dl = &b->dl;
-		if (b->dl_server)
-			b_dl = b->dl_server;
+		a_dl = a_dl_server ?: &a->dl;
+		b_dl = b_dl_server ?: &b->dl;
 
 		return !dl_time_before(a_dl->deadline, b_dl->deadline);
 	}
@@ -266,6 +269,12 @@ static inline bool prio_less(const struct task_struct *a,
 	return false;
 }
 
+static inline bool prio_less(const struct task_struct *a,
+			     const struct task_struct *b, bool in_fi)
+{
+	return __prio_less(a, a->dl_server, b, b->dl_server, in_fi);
+}
+
 static inline bool __sched_core_less(const struct task_struct *a,
 				     const struct task_struct *b)
 {
@@ -328,6 +337,15 @@ void sched_core_dequeue(struct rq *rq, struct task_struct *p, int flags)
 		RB_CLEAR_NODE(&p->core_node);
 	}
 
+	/*
+	 * @p left this rq, so it can no longer be the pick a sibling made.
+	 * This also avoids forced idle accounting charging it once it is gone.
+	 */
+	if (rq->core_pick == p) {
+		rq->core_pick = NULL;
+		rq->core_dl_server = NULL;
+	}
+
 	/*
 	 * Migrating the last task off the cpu, with the cpu in forced idle
 	 * state. Reschedule to create an accounting edge for forced idle,
@@ -338,6 +356,15 @@ void sched_core_dequeue(struct rq *rq, struct task_struct *p, int flags)
 		resched_curr(rq);
 }
 
+/*
+ * An idle CPU with an empty runqueue must still call pick_next_task() while
+ * the core is forced idle. Only that pick ends or re-examines the forced idle.
+ */
+static inline bool sched_core_idle_needs_pick(struct rq *rq)
+{
+	return sched_core_enabled(rq) && rq->core->core_forceidle_count;
+}
+
 static int sched_task_is_throttled(struct task_struct *p, int cpu)
 {
 	if (p->sched_class->task_is_throttled)
@@ -541,6 +568,7 @@ void sched_core_put(void)
 static inline void sched_core_enqueue(struct rq *rq, struct task_struct *p) { }
 static inline void
 sched_core_dequeue(struct rq *rq, struct task_struct *p, int flags) { }
+static inline bool sched_core_idle_needs_pick(struct rq *rq) { return false; }
 
 #endif /* !CONFIG_SCHED_CORE */
 
@@ -6300,6 +6328,7 @@ pick_next_task(struct rq *rq, struct rq_flags *rf)
 	__must_hold(__rq_lockp(rq))
 {
 	struct task_struct *next, *p, *max;
+	struct sched_dl_entity *max_dl_server;
 	bool fi_before = false;
 	bool core_clock_u
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cfs_prio_less`
- 外部函数：`cpu_of`
- 外部函数：`delayacct_irq`
- 外部函数：`dl_prio`
- 外部函数：`dl_time_before`
- 外部函数：`fetch_or`
- 外部函数：`ge`
- 外部函数：`irq_time_read`
- 外部函数：`irqtime_enabled`
- 外部函数：`l`
- 外部函数：`lockdep_assert_rq_held`
- 外部函数：`paravirt_steal_clock`
- 外部函数：`prio_less`
- 外部函数：`rb_add`
- 外部函数：`rb_entry`
- 外部函数：`rb_find_first`
- 外部函数：`rb_next`
- 外部函数：`rb_sched_core_less`
- 外部函数：`resched_curr`
- 外部函数：`rt_or_dl_prio`
- 外部函数：`sched_clock_cpu`
- 外部函数：`sched_core_next`
- 外部函数：`sched_feat`
- 外部函数：`scx_prio_less`
- 外部函数：`scx_rq_clock_update`
- 外部函数：`static_branch_unlikely`
- 外部函数：`task_cpu`
- 外部函数：`typeof`
- 外部函数：`unlikely`
- 外部函数：`update_irq_load_avg`
- 外部函数：`update_rq_clock_pelt`
- 大写宏：`CFS`
- 大写宏：`CONFIG_HAVE_SCHED_AVG_IRQ`
- 大写宏：`CONFIG_IRQ_TIME_ACCOUNTING`
- 大写宏：`CONFIG_PARAVIRT_TIME_ACCOUNTING`
- 大写宏：`CONFIG_SCHED_CLASS_EXT`
- 大写宏：`CONFIG_SCHED_CORE`
- 大写宏：`DEFINE_STATIC_KEY_FALSE`
- 大写宏：`IRQ`
- 大写宏：`MAX_NICE`
- 大写宏：`MAX_RT_PRIO`
- 大写宏：`NONTASK_CAPACITY`
- 大写宏：`NULL`
- 大写宏：`RB_CLEAR_NODE`
- 大写宏：`RQCF_ACT_SKIP`
- 大写宏：`RQCF_UPDATED`
- 大写宏：`WARN_DOUBLE_CLOCK`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`But`
- 外部类型：`In`
- 外部类型：`It`
- 外部类型：`Migrating`
- 外部类型：`Reschedule`
- 外部类型：`Since`
- 外部类型：`This`
- 外部类型：`When`
- 外部类型：`rb_node`
- 外部类型：`rq`
- 外部类型：`sched_dl_entity`
- 外部类型：`task_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5938ece7f5` → 本草稿移入 `cases/defect/auto-linux-5938ece7f5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
