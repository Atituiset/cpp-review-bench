# auto-postgres-557058ff11

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9f6cbe516a97b86d400e4a239443cf92d19c8f4c](https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 35 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9f6cbe516a97b86d400e4a239443cf92d19c8f4c (https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 835；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9f6cbe516a97b86d400e4a239443cf92d19c8f4c Fix stopping of unrelated replication workers. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -681,6 +681,26 @@ logicalrep_worker_stop(LogicalRepWorkerType wtype, Oid subid, Oid relid)
 	LWLockRelease(LogicalRepWorkerLock);
 }
 
+/*
+ * Stop all the logical replication workers for the given subscription.
+ */
+void
+logicalrep_workers_stop(Oid subid)
+{
+	LWLockAcquire(LogicalRepWorkerLock, LW_SHARED);
+
+	for (int i = 0; i < max_logical_replication_workers; i++)
+	{
+		LogicalRepWorker *w = &LogicalRepCtx->workers[i];
+
+		/* Parallel apply workers are stopped by their leader. */
+		if (w->in_use && w->subid == subid && !isParallelApplyWorker(w))
+			logicalrep_worker_stop_internal(w, SIGTERM);
+	}
+
+	LWLockRelease(LogicalRepWorkerLock);
+}
+
 /*
  * Stop the given logical replication parallel apply worker.
  *
@@ -808,9 +828,6 @@ logicalrep_worker_detach(void)
 	/* Stop the parallel apply workers. */
 	if (am_leader_apply_worker())
 	{
-		List	   *workers;
-		ListCell   *lc;
-
 		/*
 		 * Detach from the error_mq_handle for all parallel apply workers
 		 * before terminating them. This prevents the leader apply worker from
@@ -821,18 +838,17 @@ logicalrep_worker_detach(void)
 
 		LWLockAcquire(LogicalRepWorkerLock, LW_SHARED);
 
-		workers = logicalrep_workers_find(MyLogicalRepWorker->subid, true, false);
-		foreach(lc, workers)
+		for (int i = 0; i < max_logical_replication_workers; i++)
 		{
-			LogicalRepWorker *w = (LogicalRepWorker *) lfirst(lc);
+			LogicalRepWorker *w = &LogicalRepCtx->workers[i];
 
-			if (isParallelApplyWorker(w))
+			if (isParallelApplyWorker(w) &&
+				w->subid == MyLogicalRepWorker->subid &&
+				w->proc)
 				logicalrep_worker_stop_internal(w, SIGTERM);
 		}
 
 		LWLockRelease(LogicalRepWorkerLock);
-
-		list_free(workers);
 	}
 
 	/* Block concurrent access. */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`am_leader_apply_worker`
- 外部函数：`isParallelApplyWorker`
- 外部函数：`kill`
- 外部函数：`lappend`
- 外部函数：`lfirst`
- 外部函数：`list_free`
- 大写宏：`CHECK_FOR_INTERRUPTS`
- 大写宏：`LW_SHARED`
- 大写宏：`NIL`
- 大写宏：`SIGTERM`
- 大写宏：`WAIT_EVENT_BGWORKER_SHUTDOWN`
- 大写宏：`WAIT_EVENT_BGWORKER_STARTUP`
- 大写宏：`WL_EXIT_ON_PM_DEATH`
- 大写宏：`WL_LATCH_SET`
- 大写宏：`WL_TIMEOUT`
- 外部类型：`Block`
- 外部类型：`Check`
- 外部类型：`Detach`
- 外部类型：`If`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`LogicalRepCtx`
- 外部类型：`LogicalRepWorker`
- 外部类型：`LogicalRepWorkerLock`
- 外部类型：`MyLatch`
- 外部类型：`MyLogicalRepWorker`
- 外部类型：`Now`
- 外部类型：`Oid`
- 外部类型：`Recheck`
- 外部类型：`Remember`
- 外部类型：`Search`
- 外部类型：`Stop`
- 外部类型：`This`
- 外部类型：`Wait`
- 外部类型：`Worker`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-557058ff11` → 本草稿移入 `cases/defect/auto-postgres-557058ff11/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
