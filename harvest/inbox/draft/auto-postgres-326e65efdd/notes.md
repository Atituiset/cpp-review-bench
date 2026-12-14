# auto-postgres-326e65efdd

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#882a01ede806fc8bf6cbe7e90e5ddf57af6261ab](https://github.com/postgres/postgres/commit/882a01ede806fc8bf6cbe7e90e5ddf57af6261ab) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 27 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #882a01ede806fc8bf6cbe7e90e5ddf57af6261ab (https://github.com/postgres/postgres/commit/882a01ede806fc8bf6cbe7e90e5ddf57af6261ab)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 5404；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 882a01ede806fc8bf6cbe7e90e5ddf57af6261ab Revert "Do not reset statement_timeout indicator outside of ProcessInterrupts" :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3613,35 +3613,39 @@ ProcessInterrupts(void)
 			get_timeout_finish_time(STATEMENT_TIMEOUT) < get_timeout_finish_time(LOCK_TIMEOUT))
 			lock_timeout_occurred = false;	/* report stmt timeout */
 
+		if (lock_timeout_occurred)
+		{
+			LockErrorCleanup();
+			ereport(ERROR,
+					(errcode(ERRCODE_LOCK_NOT_AVAILABLE),
+					 errmsg("canceling statement due to lock timeout")));
+		}
+		if (stmt_timeout_occurred)
+		{
+			LockErrorCleanup();
+			ereport(ERROR,
+					(errcode(ERRCODE_QUERY_CANCELED),
+					 errmsg("canceling statement due to statement timeout")));
+		}
+		if (AmAutoVacuumWorkerProcess())
+		{
+			LockErrorCleanup();
+			ereport(ERROR,
+					(errcode(ERRCODE_QUERY_CANCELED),
+					 errmsg("canceling autovacuum task")));
+		}
+
 		/*
-		 * If we must process an interrupt, either a cancel request or a
-		 * timeout, but we're in the state of reading a command from the
-		 * client, that means we were too slow to process that interrupt.
-		 * There's nothing we can do about that query now, and canceling the
-		 * next one would be a mistake; sending an extra error message would
-		 * accomplish nothing.  Do nothing in that case.  Otherwise, throw an
-		 * appropriate error.
+		 * If we are reading a command from the client, just ignore the cancel
+		 * request --- sending an extra error message won't accomplish
+		 * anything.  Otherwise, go ahead and throw the error.
 		 */
 		if (!DoingCommandRead)
 		{
 			LockErrorCleanup();
-
-			if (lock_timeout_occurred)
-				ereport(ERROR,
-						errcode(ERRCODE_LOCK_NOT_AVAILABLE),
-						errmsg("canceling statement due to lock timeout"));
-			else if (stmt_timeout_occurred)
-				ereport(ERROR,
-						errcode(ERRCODE_QUERY_CANCELED),
-						errmsg("canceling statement due to statement timeout"));
-			else if (AmAutoVacuumWorkerProcess())
-				ereport(ERROR,
-						errcode(ERRCODE_QUERY_CANCELED),
-						errmsg("canceling autovacuum task"));
-			else
-				ereport(ERROR,
-						errcode(ERRCODE_QUERY_CANCELED),
-						errmsg("canceling statement due to user request"));
+			ereport(ERROR,
+					(errcode(ERRCODE_QUERY_CANCELED),
+					 errmsg("canceling statement due to user request")));
 		}
 	}
 
@@ -5390,42 +5394,32 @@ log_disconnections(int code, Datum arg)
  * If there's already a timeout running, don't restart the timer.  That
  * enables compromises between accuracy of timeouts and cost of starting a
  * timeout.
- *
- * Restarting the timer if it already fired would lose the indicator, so we
- * don't do anything in that case either.  ProcessInterrupts() will do it when
- * processing the cancel.
  */
 static void
 enable_statement_timeout(void)
 {
 	/* must be within an xact */
 	Assert(xact_started);
 
-	if (StatementTimeout > 0 &&
-		(StatementTimeout < TransactionTimeout || TransactionTimeout == 0))
+	if (StatementTimeout > 0
+		&& (StatementTimeout < TransactionTimeout || TransactionTimeout == 0))
 	{
-		/* Start the timer if we can do so without damage. */
-		if (!get_timeout_active(STATEMENT_TIMEOUT) &&
-			!get_timeout_indicator(STATEMENT_TIMEOUT, false))
+		if (!get_timeout_active(STATEMENT_TIMEOUT))
 			enable_timeout_after(STATEMENT_TIMEOUT, StatementTimeout);
 	}
 	else
 	{
-		disable_statement_timeout();
+		if (get_timeout_active(STATEMENT_TIMEOUT))
+			disable_timeout(STATEMENT_TIMEOUT, false);
 	}
 }
 
 /*
  * Disable statement timeout, if active.
- *
- * We preserve the indicator flag: otherwise in the rare case where the
- * timeout fires between get_timeout_active and disable_timeout, we'd lose
- * the knowledge in ProcessInterrupts that the SIGINT came from a statement
- * timeout.
  */
 static void
 disable_statement_timeout(void)
 {
 	if (get_timeout_active(STATEMENT_TIMEOUT))
-		disable_timeout(STATEMENT_TIMEOUT, true);
+		disable_timeout(STATEMENT_TIMEOUT, false);
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`disable_timeout`
- 外部函数：`enable_timeout_after`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`get_timeout_active`
- 外部函数：`get_timeout_finish_time`
- 外部函数：`get_timeout_indicator`
- 大写宏：`ERRCODE_LOCK_NOT_AVAILABLE`
- 大写宏：`ERRCODE_QUERY_CANCELED`
- 大写宏：`ERROR`
- 大写宏：`LOCK_TIMEOUT`
- 大写宏：`SIGINT`
- 大写宏：`STATEMENT_TIMEOUT`
- 外部类型：`Disable`
- 外部类型：`Do`
- 外部类型：`DoingCommandRead`
- 外部类型：`If`
- 外部类型：`Otherwise`
- 外部类型：`ProcessInterrupts`
- 外部类型：`Restarting`
- 外部类型：`Start`
- 外部类型：`StatementTimeout`
- 外部类型：`That`
- 外部类型：`There`
- 外部类型：`TransactionTimeout`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-326e65efdd` → 本草稿移入 `cases/defect/auto-postgres-326e65efdd/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
