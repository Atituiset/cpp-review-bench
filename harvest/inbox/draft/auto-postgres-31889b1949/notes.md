# auto-postgres-31889b1949

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#e86c181b76c19b842195ba6006739d3844d5ddbe](https://github.com/postgres/postgres/commit/e86c181b76c19b842195ba6006739d3844d5ddbe) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e86c181b76c19b842195ba6006739d3844d5ddbe (https://github.com/postgres/postgres/commit/e86c181b76c19b842195ba6006739d3844d5ddbe)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 144；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e86c181b76c19b842195ba6006739d3844d5ddbe psql: Don't process rest of the line after cancellation :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -88,10 +88,22 @@ MainLoop(FILE *source)
 		 */
 		if (CancelRequested)
 		{
+			/* reset parsing state */
+			psql_scan_reset(scan_state);
+			resetPQExpBuffer(query_buf);
+			resetPQExpBuffer(history_buf);
+			count_eof = 0;
+			slashCmdStatus = PSQL_CMD_UNKNOWN;
+			prompt_status = PROMPT_READY;
+			need_redisplay = false;
+			pset.stmt_lineno = 1;
+
 			if (!pset.cur_cmd_interactive)
 			{
 				/*
-				 * You get here if you stopped a script with Ctrl-C.
+				 * You get here if you stopped a script with Ctrl-C.  Leave
+				 * CancelRequested set, so that any enclosing scripts are
+				 * aborted too.
 				 */
 				successResult = EXIT_USER;
 				break;
@@ -140,20 +152,8 @@ MainLoop(FILE *source)
 		/* Did the user hit Ctrl-C while we were waiting for input? */
 		if (prompt_ctx.canceled)
 		{
-			/* reset parsing state */
-			psql_scan_finish(scan_state);
-			psql_scan_reset(scan_state);
-			resetPQExpBuffer(query_buf);
-			resetPQExpBuffer(history_buf);
-			count_eof = 0;
-			slashCmdStatus = PSQL_CMD_UNKNOWN;
-			prompt_status = PROMPT_READY;
-			need_redisplay = false;
-			pset.stmt_lineno = 1;
-
 			if (pset.cur_cmd_interactive)
 			{
-				CancelRequested = false;
 				putc('\n', stdout);
 
 				/*
@@ -165,17 +165,14 @@ MainLoop(FILE *source)
 					pg_log_error("\\if: escaped");
 					conditional_stack_pop(cond_stack);
 				}
-				continue;
-			}
-			else
-			{
-				/*
-				 * leave CancelRequested set, so that any enclosing scripts
-				 * are aborted too.
-				 */
-				successResult = EXIT_USER;
-				break;
 			}
+
+			/*
+			 * The signal handler set CancelRequested, so parsing state is
+			 * reset at the top of the loop.
+			 */
+			Assert(CancelRequested);
+			continue;
 		}
 
 		/*
@@ -388,7 +385,7 @@ MainLoop(FILE *source)
 		success = true;
 		line_saved_in_history = false;
 
-		while (success || !die_on_error)
+		while ((success || !die_on_error) && !CancelRequested)
 		{
 			PsqlScanResult scan_result;
 			promptStatus_t prompt_tmp = prompt_status;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`conditional_stack_pop`
- 外部函数：`pg_log_error`
- 外部函数：`psql_scan_finish`
- 外部函数：`psql_scan_reset`
- 外部函数：`putc`
- 外部函数：`resetPQExpBuffer`
- 大写宏：`EXIT_USER`
- 大写宏：`PROMPT_READY`
- 大写宏：`PSQL_CMD_UNKNOWN`
- 外部类型：`CancelRequested`
- 外部类型：`Ctrl`
- 外部类型：`Did`
- 外部类型：`PsqlScanResult`
- 外部类型：`You`
- 外部类型：`promptStatus_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-31889b1949` → 本草稿移入 `cases/defect/auto-postgres-31889b1949/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
