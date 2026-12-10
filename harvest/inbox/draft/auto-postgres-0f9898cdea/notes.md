# auto-postgres-0f9898cdea

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#5fa3fa39b05c9954eb5ed5a9af798ecebe1a6d82](https://github.com/postgres/postgres/commit/5fa3fa39b05c9954eb5ed5a9af798ecebe1a6d82) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5fa3fa39b05c9954eb5ed5a9af798ecebe1a6d82 (https://github.com/postgres/postgres/commit/5fa3fa39b05c9954eb5ed5a9af798ecebe1a6d82)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2588；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5fa3fa39b05c9954eb5ed5a9af798ecebe1a6d82 Make use of check_mut_excl_opts() in more places. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2585,12 +2585,8 @@ main(int argc, char **argv)
 	 * Can't use --format with --target. Without --target, default format is
 	 * tar.
 	 */
-	if (backup_target != NULL && format != '\0')
-	{
-		pg_log_error("cannot specify both format and backup target");
-		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-		exit(1);
-	}
+	check_mut_excl_opts(format != '\0', "-F/--format",
+						backup_target != NULL, "-t/--target");
 	if (format == '\0')
 		format = 'p';
 
@@ -2603,12 +2599,8 @@ main(int argc, char **argv)
 		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
 		exit(1);
 	}
-	if (basedir != NULL && backup_target != NULL)
-	{
-		pg_log_error("cannot specify both output directory and backup target");
-		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-		exit(1);
-	}
+	check_mut_excl_opts(basedir != NULL, "-D/--pgdata",
+						backup_target != NULL, "-t/--target");
 
 	/*
 	 * If the user has not specified where to perform backup compression,
@@ -2699,16 +2691,10 @@ main(int argc, char **argv)
 	/*
 	 * Sanity checks for replication slot options.
 	 */
+	check_mut_excl_opts(no_slot, "--no-slot",
+						replication_slot != NULL, "-S/--slot");
 	if (no_slot)
-	{
-		if (replication_slot)
-		{
-			pg_log_error("--no-slot cannot be used with slot name");
-			pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-			exit(1);
-		}
 		temp_replication_slot = false;
-	}
 
 	if (create_slot)
 	{
@@ -2719,27 +2705,15 @@ main(int argc, char **argv)
 			pg_log_error_hint("Try \"%s --help\" for more information.", progname);
 			exit(1);
 		}
-
-		if (no_slot)
-		{
-			pg_log_error("%s and %s are incompatible options",
-						 "--create-slot", "--no-slot");
-			pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-			exit(1);
-		}
 	}
 
 	/*
 	 * Sanity checks on WAL directory.
 	 */
+	check_mut_excl_opts(xlog_dir != NULL, "--waldir",
+						backup_target != NULL, "-t/--target");
 	if (xlog_dir)
 	{
-		if (backup_target != NULL)
-		{
-			pg_log_error("WAL directory location cannot be specified along with a backup target");
-			pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-			exit(1);
-		}
 		if (format != 'p')
 		{
 			pg_log_error("WAL directory location can only be specified in plain mode");
@@ -2760,32 +2734,16 @@ main(int argc, char **argv)
 	/*
 	 * Sanity checks for progress reporting options.
 	 */
-	if (showprogress && !estimatesize)
-	{
-		pg_log_error("%s and %s are incompatible options",
-					 "--progress", "--no-estimate-size");
-		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-		exit(1);
-	}
+	check_mut_excl_opts(showprogress, "-P/--progress",
+						!estimatesize, "--no-estimate-size");
 
 	/*
 	 * Sanity checks for backup manifest options.
 	 */
-	if (!manifest && manifest_checksums != NULL)
-	{
-		pg_log_error("%s and %s are incompatible options",
-					 "--no-manifest", "--manifest-checksums");
-		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-		exit(1);
-	}
-
-	if (!manifest && manifest_force_encode)
-	{
-		pg_log_error("%s and %s are incompatible options",
-					 "--no-manifest", "--manifest-force-encode");
-		pg_log_error_hint("Try \"%s --help\" for more information.", progname);
-		exit(1);
-	}
+	check_mut_excl_opts(!manifest, "--no-manifest",
+						manifest_checksums != NULL, "--manifest-checksums");
+	check_mut_excl_opts(!manifest, "--no-manifest",
+						manifest_force_encode, "--manifest-force-encode");
 
 	/* connection in replication mode to server */
 	conn = GetConnection();
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`exit`
- 外部函数：`pg_log_error`
- 外部函数：`pg_log_error_hint`
- 大写宏：`NULL`
- 大写宏：`WAL`
- 外部类型：`Can`
- 外部类型：`If`
- 外部类型：`Sanity`
- 外部类型：`Try`
- 外部类型：`Without`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-0f9898cdea` → 本草稿移入 `cases/defect/auto-postgres-0f9898cdea/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
