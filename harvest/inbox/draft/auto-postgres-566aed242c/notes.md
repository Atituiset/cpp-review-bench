# auto-postgres-566aed242c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#cdb9c0540f05c4b57f6faa0df1faff8877913384](https://github.com/postgres/postgres/commit/cdb9c0540f05c4b57f6faa0df1faff8877913384) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #cdb9c0540f05c4b57f6faa0df1faff8877913384 (https://github.com/postgres/postgres/commit/cdb9c0540f05c4b57f6faa0df1faff8877913384)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 67；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT cdb9c0540f05c4b57f6faa0df1faff8877913384 psql: Fix crash on Ctrl-C in a prompt in a nested script :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -59,12 +59,15 @@ static void finishInput(void);
  * query_buf: buffer containing lines already read in the current command
  * (query_buf is not modified here, but may be consulted for tab completion)
  *
- * The result is a malloc'd string.
+ * prompt_ctx can optionally be provided to allow the wait to be canceled by
+ * SIGINT, like in pg_get_line_append().  If canceled, the result is NULL and
+ * prompt_ctx->canceled is set to true.
  *
- * Caller *must* have set up sigint_interrupt_jmp before calling.
+ * The result is a malloc'd string, or NULL on EOF or cancellation.
  */
 char *
-gets_interactive(const char *prompt, PQExpBuffer query_buf)
+gets_interactive(const char *prompt, PQExpBuffer query_buf,
+				 PromptInterruptContext *prompt_ctx)
 {
 #ifdef USE_READLINE
 	if (useReadline)
@@ -85,13 +88,25 @@ gets_interactive(const char *prompt, PQExpBuffer query_buf)
 		/* Make current query_buf available to tab completion callback */
 		tab_completion_query_buf = query_buf;
 
-		/* Enable SIGINT to longjmp to sigint_interrupt_jmp */
-		sigint_interrupt_enabled = true;
+		/* Establish longjmp destination for Ctrl-C */
+		if (prompt_ctx &&
+			sigsetjmp(*((sigjmp_buf *) prompt_ctx->jmpbuf), 1) != 0)
+		{
+			/* got here with longjmp */
+			tab_completion_query_buf = NULL;
+			prompt_ctx->canceled = true;
+			return NULL;
+		}
+
+		/* Enable longjmp while waiting for input */
+		if (prompt_ctx)
+			*(prompt_ctx->enabled) = true;
 
 		result = readline(prompt);
 
-		/* Disable SIGINT again */
-		sigint_interrupt_enabled = false;
+		/* Disable longjmp again */
+		if (prompt_ctx)
+			*(prompt_ctx->enabled) = false;
 
 		/* Pure neatnik-ism */
 		tab_completion_query_buf = NULL;
@@ -102,7 +117,7 @@ gets_interactive(const char *prompt, PQExpBuffer query_buf)
 
 	fputs(prompt, stdout);
 	fflush(stdout);
-	return gets_fromFile(stdin);
+	return gets_fromFile(stdin, prompt_ctx);
 }
 
 
@@ -175,15 +190,18 @@ pg_send_history(PQExpBuffer history_buf)
  * gets_fromFile
  *
  * Gets a line of noninteractive input from a file (which could be stdin).
- * The result is a malloc'd string, or NULL on EOF or input error.
+ * The result is a malloc'd string, or NULL on EOF, input error, or
+ * cancellation.
  *
- * Caller *must* have set up sigint_interrupt_jmp before calling.
+ * prompt_ctx can optionally be provided to allow the wait to be canceled by
+ * SIGINT, like in pg_get_line_append().  If canceled, prompt_ctx->canceled is
+ * set to true.
  *
  * Note: we re-use a static PQExpBuffer for each call.  This is to avoid
  * leaking memory if interrupted by SIGINT.
  */
 char *
-gets_fromFile(FILE *source)
+gets_fromFile(FILE *source, PromptInterruptContext *prompt_ctx)
 {
 	static PQExpBuffer buffer = NULL;
 
@@ -194,18 +212,28 @@ gets_fromFile(FILE *source)
 	else
 		resetPQExpBuffer(buffer);
 
+	/* Establish longjmp destination for Ctrl-C */
+	if (prompt_ctx && sigsetjmp(*((sigjmp_buf *) prompt_ctx->jmpbuf), 1) != 0)
+	{
+		/* got here with longjmp */
+		prompt_ctx->canceled = true;
+		return NULL;
+	}
+
 	for (;;)
 	{
 		char	   *result;
 
-		/* Enable SIGINT to longjmp to sigint_interrupt_jmp */
-		sigint_interrupt_enabled = true;
+		/* Enable longjmp while waiting for input */
+		if (prompt_ctx)
+			*(prompt_ctx->enabled) = true;
 
 		/* Get some data */
 		result = fgets(line, sizeof(line), source);
 
-		/* Disable SIGINT again */
-		sigint_interrupt_enabled = false;
+		/* Disable longjmp again */
+		if (prompt_ctx)
+			*(prompt_ctx->enabled) = false;
 
 		/* EOF or error? */
 		if (result == NULL)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fflush`
- 外部函数：`fgets`
- 外部函数：`fputs`
- 外部函数：`gets_fromFile`
- 外部函数：`readline`
- 外部函数：`resetPQExpBuffer`
- 大写宏：`EOF`
- 大写宏：`FILE`
- 大写宏：`NULL`
- 大写宏：`SIGINT`
- 大写宏：`USE_READLINE`
- 外部类型：`Caller`
- 外部类型：`Disable`
- 外部类型：`Enable`
- 外部类型：`Get`
- 外部类型：`Gets`
- 外部类型：`Make`
- 外部类型：`Note`
- 外部类型：`PQExpBuffer`
- 外部类型：`Pure`
- 外部类型：`The`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-566aed242c` → 本草稿移入 `cases/defect/auto-postgres-566aed242c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
