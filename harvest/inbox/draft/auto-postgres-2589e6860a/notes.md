# auto-postgres-2589e6860a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#a55b908ff946cdd3ce32c0ba8e82288af1a89b0d](https://github.com/postgres/postgres/commit/a55b908ff946cdd3ce32c0ba8e82288af1a89b0d) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 22（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a55b908ff946cdd3ce32c0ba8e82288af1a89b0d (https://github.com/postgres/postgres/commit/a55b908ff946cdd3ce32c0ba8e82288af1a89b0d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 104；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a55b908ff946cdd3ce32c0ba8e82288af1a89b0d Remove strftime workarounds for -Wformat-y2k :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -101,7 +101,6 @@ main(int argc, char *argv[])
 	char		pgctime_str[128];
 	char		ckpttime_str[128];
 	char		mock_auth_nonce_str[MOCK_AUTH_NONCE_LEN * 2 + 1];
-	const char *strftime_fmt = "%c";
 	const char *progname;
 	char		xlogfilename[MAXFNAMELEN];
 	int			c;
@@ -199,23 +198,20 @@ main(int argc, char *argv[])
 	 * timestamps are within the range of time_t; that should be the case in
 	 * all foreseeable circumstances, so we don't bother importing the
 	 * backend's timezone library into pg_controldata.
-	 *
-	 * Use variable for format to suppress overly-anal-retentive gcc warning
-	 * about %c
 	 */
 	time_tmp = (time_t) ControlFile->time;
 	tm_tmp = localtime(&time_tmp);
 
 	if (tm_tmp != NULL)
-		strftime(pgctime_str, sizeof(pgctime_str), strftime_fmt, tm_tmp);
+		strftime(pgctime_str, sizeof(pgctime_str), "%c", tm_tmp);
 	else
 		snprintf(pgctime_str, sizeof(pgctime_str), _("???"));
 
 	time_tmp = (time_t) ControlFile->checkPointCopy.time;
 	tm_tmp = localtime(&time_tmp);
 
 	if (tm_tmp != NULL)
-		strftime(ckpttime_str, sizeof(ckpttime_str), strftime_fmt, tm_tmp);
+		strftime(ckpttime_str, sizeof(ckpttime_str), "%c", tm_tmp);
 	else
 		snprintf(ckpttime_str, sizeof(ckpttime_str), _("???"));
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_`
- 外部函数：`localtime`
- 外部函数：`snprintf`
- 外部函数：`strftime`
- 大写宏：`MAXFNAMELEN`
- 大写宏：`MOCK_AUTH_NONCE_LEN`
- 大写宏：`NULL`
- 外部类型：`ControlFile`
- 外部类型：`Use`
- 外部类型：`time_t`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-postgres-2589e6860a` → 本草稿移入 `cases/defect/auto-postgres-2589e6860a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
