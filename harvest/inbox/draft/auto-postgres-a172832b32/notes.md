# auto-postgres-a172832b32

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f6216390ef56ea403b146a1c5b90c50e087d4b69](https://github.com/postgres/postgres/commit/f6216390ef56ea403b146a1c5b90c50e087d4b69) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 28（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f6216390ef56ea403b146a1c5b90c50e087d4b69 (https://github.com/postgres/postgres/commit/f6216390ef56ea403b146a1c5b90c50e087d4b69)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 317；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f6216390ef56ea403b146a1c5b90c50e087d4b69 pg_upgrade: Add --transfer-mode. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -63,6 +63,7 @@ parseCommandLine(int argc, char *argv[])
 		{"no-statistics", no_argument, NULL, 5},
 		{"set-char-signedness", required_argument, NULL, 6},
 		{"swap", no_argument, NULL, 7},
+		{"transfer-mode", required_argument, NULL, 8},
 
 		{NULL, 0, NULL, 0}
 	};
@@ -234,6 +235,21 @@ parseCommandLine(int argc, char *argv[])
 				user_opts.transfer_mode = TRANSFER_MODE_SWAP;
 				break;
 
+			case 8:
+				if (strcmp(optarg, "clone") == 0)
+					user_opts.transfer_mode = TRANSFER_MODE_CLONE;
+				else if (strcmp(optarg, "copy") == 0)
+					user_opts.transfer_mode = TRANSFER_MODE_COPY;
+				else if (strcmp(optarg, "copy-file-range") == 0)
+					user_opts.transfer_mode = TRANSFER_MODE_COPY_FILE_RANGE;
+				else if (strcmp(optarg, "link") == 0)
+					user_opts.transfer_mode = TRANSFER_MODE_LINK;
+				else if (strcmp(optarg, "swap") == 0)
+					user_opts.transfer_mode = TRANSFER_MODE_SWAP;
+				else
+					pg_fatal("invalid argument for option %s", "--transfer-mode");
+				break;
+
 			default:
 				fprintf(stderr, _("Try \"%s --help\" for more information.\n"),
 						os_info.progname);
@@ -314,7 +330,7 @@ usage(void)
 	printf(_("  -d, --old-datadir=DATADIR     old cluster data directory\n"));
 	printf(_("  -D, --new-datadir=DATADIR     new cluster data directory\n"));
 	printf(_("  -j, --jobs=NUM                number of simultaneous processes or threads to use\n"));
-	printf(_("  -k, --link                    link instead of copying files to new cluster\n"));
+	printf(_("  -k, --link                    (same as --transfer-mode=link, deprecated)\n"));
 	printf(_("  -N, --no-sync                 do not wait for changes to be written safely to disk\n"));
 	printf(_("  -o, --old-options=OPTIONS     old cluster options to pass to the server\n"));
 	printf(_("  -O, --new-options=OPTIONS     new cluster options to pass to the server\n"));
@@ -325,14 +341,18 @@ usage(void)
 	printf(_("  -U, --username=NAME           cluster superuser (default \"%s\")\n"), os_info.user);
 	printf(_("  -v, --verbose                 enable verbose internal logging\n"));
 	printf(_("  -V, --version                 display version information, then exit\n"));
-	printf(_("  --clone                       clone instead of copying files to new cluster\n"));
-	printf(_("  --copy                        copy files to new cluster (default)\n"));
-	printf(_("  --copy-file-range             copy files to new cluster with copy_file_range\n"));
+	printf(_("  --clone                       (same as --transfer-mode=clone, deprecated)\n"));
+	printf(_("  --copy                        (same as --transfer-mode=copy, deprecated)\n"));
+	printf(_("  --copy-file-range             (same as --transfer-mode=copy-file-range,\n"
+			 "                                deprecated)\n"));
 	printf(_("  --no-statistics               do not import statistics from old cluster\n"));
 	printf(_("  --set-char-signedness=OPTION  set new cluster char signedness to \"signed\" or\n"
 			 "                                \"unsigned\"\n"));
-	printf(_("  --swap                        move data directories to new cluster\n"));
+	printf(_("  --swap                        (same as --transfer-mode=swap, deprecated)\n"));
 	printf(_("  --sync-method=METHOD          set method for syncing files to disk\n"));
+	printf(_("  --transfer-mode=MODE          set file transfer mode to \"clone\",\n"
+			 "                                \"copy\" (default), \"copy-file-range\", \"link\",\n"
+			 "                                or \"swap\"\n"));
 	printf(_("  -?, --help                    show this help, then exit\n"));
 	printf(_("\n"
 			 "Before running pg_upgrade you must:\n"
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_`
- 外部函数：`cluster`
- 外部函数：`fprintf`
- 外部函数：`printf`
- 外部函数：`superuser`
- 大写宏：`DATADIR`
- 大写宏：`METHOD`
- 大写宏：`NAME`
- 大写宏：`NULL`
- 大写宏：`NUM`
- 大写宏：`OPTION`
- 大写宏：`OPTIONS`
- 大写宏：`TRANSFER_MODE_SWAP`
- 外部类型：`Before`
- 外部类型：`Try`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-a172832b32` → 本草稿移入 `cases/defect/auto-postgres-a172832b32/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
