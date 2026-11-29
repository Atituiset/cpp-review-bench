# auto-postgres-25c3a0ab6b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f836f25b6f095f3b23762026831d2fab6117087c](https://github.com/postgres/postgres/commit/f836f25b6f095f3b23762026831d2fab6117087c) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f836f25b6f095f3b23762026831d2fab6117087c (https://github.com/postgres/postgres/commit/f836f25b6f095f3b23762026831d2fab6117087c)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 1021；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f836f25b6f095f3b23762026831d2fab6117087c Detach parallel DSM segment after workers have exited :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -961,8 +961,8 @@ WaitForParallelWorkersToExit(ParallelContext *pcxt)
  *
  * If expecting a clean exit, you should use WaitForParallelWorkersToFinish()
  * first, before calling this function.  When this function is invoked, any
- * remaining workers are forcibly killed; the dynamic shared memory segment
- * is unmapped; and we then wait (uninterruptibly) for the workers to exit.
+ * remaining workers are forcibly killed; we then wait (uninterruptibly) for
+ * the workers to exit; and the dynamic shared memory segment is unmapped.
  */
 void
 DestroyParallelContext(ParallelContext *pcxt)
@@ -992,6 +992,20 @@ DestroyParallelContext(ParallelContext *pcxt)
 		}
 	}
 
+	/*
+	 * Wait for the workers to exit before detaching the segment, as a worker
+	 * still starting up may not have attached to it yet, and would fail to do
+	 * so once the segment is gone.  Any worker still running has been asked
+	 * to terminate.
+	 *
+	 * We can't finish transaction commit or abort until all of the workers
+	 * have exited.  This means, in particular, that we can't respond to
+	 * interrupts at this stage.
+	 */
+	HOLD_INTERRUPTS();
+	WaitForParallelWorkersToExit(pcxt);
+	RESUME_INTERRUPTS();
+
 	/*
 	 * If we have allocated a shared memory segment, detach it.  This will
 	 * implicitly detach the error queues, and any other shared memory queues,
@@ -1013,15 +1027,6 @@ DestroyParallelContext(ParallelContext *pcxt)
 		pcxt->private_memory = NULL;
 	}
 
-	/*
-	 * We can't finish transaction commit or abort until all of the workers
-	 * have exited.  This means, in particular, that we can't respond to
-	 * interrupts at this stage.
-	 */
-	HOLD_INTERRUPTS();
-	WaitForParallelWorkersToExit(pcxt);
-	RESUME_INTERRUPTS();
-
 	/* Free the worker array itself. */
 	if (pcxt->worker != NULL)
 	{
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dlist_delete`
- 外部函数：`dsm_detach`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`pfree`
- 外部函数：`shm_mq_detach`
- 大写宏：`BGWH_POSTMASTER_DIED`
- 大写宏：`ERRCODE_ADMIN_SHUTDOWN`
- 大写宏：`FATAL`
- 大写宏：`HOLD_INTERRUPTS`
- 大写宏：`NULL`
- 大写宏：`PANIC`
- 大写宏：`RESUME_INTERRUPTS`
- 外部类型：`AtEOSubXact_Parallel`
- 外部类型：`AtEOXact_Parallel`
- 外部类型：`Be`
- 外部类型：`BgwHandleStatus`
- 外部类型：`Free`
- 外部类型：`If`
- 外部类型：`Kill`
- 外部类型：`ParallelContext`
- 外部类型：`Release`
- 外部类型：`This`
- 外部类型：`Wait`
- 外部类型：`We`
- 外部类型：`When`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-25c3a0ab6b` → 本草稿移入 `cases/defect/auto-postgres-25c3a0ab6b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
