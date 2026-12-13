# auto-postgres-8e80c116ac

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#53f0278cba36102a3a1d05d7fbfb310884780dca](https://github.com/postgres/postgres/commit/53f0278cba36102a3a1d05d7fbfb310884780dca) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-13 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 131 |
| 编译错误数（gcc syntax-only） | 107（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #53f0278cba36102a3a1d05d7fbfb310884780dca (https://github.com/postgres/postgres/commit/53f0278cba36102a3a1d05d7fbfb310884780dca)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 9（原始 PR diff 行 2339；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 53f0278cba36102a3a1d05d7fbfb310884780dca psql: tab-completion of pub/sub options :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2335,9 +2335,24 @@ match_previous_words(int pattern_id,
 		COMPLETE_WITH_QUERY_PLUS(Query_for_list_of_schemas
 								 " AND nspname NOT LIKE E'pg\\\\_%%'",
 								 "CURRENT_SCHEMA");
-	/* ALTER PUBLICATION <name> SET ( */
-	else if (Matches("ALTER", "PUBLICATION", MatchAny, MatchAnyN, "SET", "("))
-		COMPLETE_WITH("publish", "publish_generated_columns", "publish_via_partition_root");
+	/* ALTER PUBLICATION <name> SET ( <opt> */
+	else if (HeadMatches("ALTER", "PUBLICATION", MatchAny, "SET", "(*") &&
+			 !HeadMatches("ALTER", "PUBLICATION", MatchAny, "SET", "(*)"))
+	{
+		if (ends_with(prev_wd, '(') || ends_with(prev_wd, ','))
+			COMPLETE_WITH("publish =", "publish_generated_columns =",
+						  "publish_via_partition_root");
+
+		/* Complete "ALTER PUBLICATION <name> SET ( <opt> =" */
+
+		else if (TailMatches("publish"))
+			COMPLETE_WITH("=");
+
+		else if (TailMatches("publish_generated_columns"))
+			COMPLETE_WITH("=");
+		else if (TailMatches("publish_generated_columns", "="))
+			COMPLETE_WITH("none", "stored");
+	}
 	/* ALTER SUBSCRIPTION <name> */
 	else if (Matches("ALTER", "SUBSCRIPTION", MatchAny))
 		COMPLETE_WITH("CONNECTION", "ENABLE", "DISABLE", "OWNER TO",
@@ -2358,13 +2373,49 @@ match_previous_words(int pattern_id,
 	else if (Matches("ALTER", "SUBSCRIPTION", MatchAny, "SET"))
 		COMPLETE_WITH("(", "PUBLICATION");
 	/* ALTER SUBSCRIPTION <name> SET ( */
-	else if (Matches("ALTER", "SUBSCRIPTION", MatchAny, MatchAnyN, "SET", "("))
-		COMPLETE_WITH("binary", "conflict_log_destination", "disable_on_error",
-					  "failover", "max_retention_duration", "origin",
-					  "password_required", "retain_dead_tuples",
-					  "run_as_owner", "slot_name", "streaming",
-					  "synchronous_commit", "two_phase",
-					  "wal_receiver_timeout");
+	else if (HeadMatches("ALTER", "SUBSCRIPTION", MatchAny, "SET", "(*") &&
+			 !HeadMatches("ALTER", "SUBSCRIPTION", MatchAny, "SET", "(*)"))
+	{
+		if (ends_with(prev_wd, '(') || ends_with(prev_wd, ','))
+			COMPLETE_WITH("binary", "conflict_log_destination =",
+						  "disable_on_error", "failover",
+						  "max_retention_duration =", "origin =",
+						  "password_required", "retain_dead_tuples",
+						  "run_as_owner", "slot_name =", "streaming =",
+						  "synchronous_commit =", "two_phase",
+						  "wal_receiver_timeout =");
+
+		/* ALTER SUBSCRIPTION <name> SET ( <opt> = */
+
+		else if (TailMatches("conflict_log_destination"))
+			COMPLETE_WITH("=");
+		else if (TailMatches("conflict_log_destination", "="))
+			COMPLETE_WITH("all", "log", "table");
+
+		else if (TailMatches("max_retention_duration"))
+			COMPLETE_WITH("=");
+
+		else if (TailMatches("origin"))
+			COMPLETE_WITH("=");
+		else if (TailMatches("origin", "="))
+			COMPLETE_WITH("any", "none");
+
+		else if (TailMatches("slot_name"))
+			COMPLETE_WITH("=");
+
+		else if (TailMatches("streaming"))
+			COMPLETE_WITH("=");
+		else if (TailMatches("streaming", "="))
+			COMPLETE_WITH("off", "on", "parallel");
+
+		else if (TailMatches("synchronous_commit"))
+			COMPLETE_WITH("=");
+		else if (TailMatches("synchronous_commit", "="))
+			COMPLETE_WITH("local", "off", "on", "remote_apply", "remote_write");
+
+		else if (TailMatches("wal_receiver_timeout"))
+			COMPLETE_WITH("=");
+	}
 	/* ALTER SUBSCRIPTION <name> SKIP ( */
 	else if (Matches("ALTER", "SUBSCRIPTION", MatchAny, MatchAnyN, "SKIP", "("))
 		COMPLETE_WITH("lsn");
@@ -3724,9 +3775,37 @@ match_previous_words(int pattern_id,
 								 "CURRENT_SCHEMA");
 	else if (Matches("CREATE", "PUBLICATION", MatchAny, "FOR", "TABLES", "IN", "SCHEMA", MatchAny) && (!ends_with(prev_wd, ',')))
 		COMPLETE_WITH("WITH (");
-	/* Complete "CREATE PUBLICATION <name> [...] WITH" */
-	else if (Matches("CREATE", "PUBLICATION", MatchAnyN, "WITH", "("))
-		COMPLETE_WITH("publish", "publish_generated_columns", "publish_via_partition_root");
+	/* Complete "CREATE PUBLICATION <name> ... WITH ( <opt>" */
+	else if (HeadMatches("CREATE", "PUBLICATION"))
+	{
+		bool		seen_with
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`alias`
- 外部函数：`appendPQExpBuffer`
- 外部函数：`appendPQExpBufferStr`
- 外部函数：`cimatch`
- 外部函数：`downcase_identifier`
- 外部函数：`free`
- 外部函数：`initPQExpBuffer`
- 外部函数：`isalpha`
- 外部函数：`islower`
- 外部函数：`isupper`
- 外部函数：`lengthof`
- 外部函数：`pattern`
- 外部函数：`pg_encoding_max_length`
- 外部函数：`pg_free`
- 外部函数：`pg_log_error`
- 外部函数：`pg_malloc`
- 外部函数：`pg_namespace`
- 外部函数：`pg_strdup`
- 外部函数：`pg_strncasecmp`
- 外部函数：`pg_table_is_visible`
- 外部函数：`pg_tolower`
- 外部函数：`pg_toupper`
- 外部函数：`prev_wd`
- 外部函数：`rl_completion_matches`
- 外部函数：`strcmp`
- 外部函数：`strings`
- 外部函数：`strlen`
- 外部函数：`strncmp`
- 外部函数：`strspn`
- 外部函数：`termPQExpBuffer`
- 外部函数：`tolower`
- 外部函数：`va_arg`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`word_matches`
- 大写宏：`ALL`
- 大写宏：`ALTER`
- 大写宏：`AND`
- 大写宏：`CONNECTION`
- 大写宏：`CONNECTION_OK`
- 大写宏：`CREATE`
- 大写宏：`CURRENT_SCHEMA`
- 大写宏：`DISABLE`
- 大写宏：`DISTINCT`
- 大写宏：`ENABLE`
- 大写宏：`FOR`
- 大写宏：`FROM`
- 大写宏：`IS_HIGHBIT_SET`
- 大写宏：`LIKE`
- 大写宏：`NOT`
- 大写宏：`NOT_USED`
- 大写宏：`NULL`
- 大写宏：`OWNER`
- 大写宏：`PGRES_TUPLES_OK`
- 大写宏：`PSQL_COMP_CASE_LOWER`
- 大写宏：`PSQL_COMP_CASE_PRESERVE_LOWER`
- 大写宏：`PSQL_COMP_CASE_PRESERVE_UPPER`
- 大写宏：`PUBLICATION`
- 大写宏：`RELKIND_RELATION`
- 大写宏：`REPLACE`
- 大写宏：`RULE`
- 大写宏：`SCHEMA`
- 大写宏：`SELECT`
- 大写宏：`SET`
- 大写宏：`SKIP`
- 大写宏：`SUBSCRIPTION`
- 大写宏：`TABLES`
- 大写宏：`TRIGGER`
- 大写宏：`UNRESERVED_KEYWORD`
- 大写宏：`VA_ARGS_NARGS`
- 大写宏：`WHERE`
- 大写宏：`WITH`
- 外部类型：`Additional`
- 外部类型：`Check`
- 外部类型：`Clean`
- 外部类型：`Complete`
- 外部类型：`Convert`
- 外部类型：`Count`
- 外部类型：`Either`
- 外部类型：`Else`
- 外部类型：`Even`
- 外部类型：`Finally`
- 外部类型：`Find`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Found`
- 外部类型：`Get`
- 外部类型：`Hack`
- 外部类型：`Handle`
- 外部类型：`Head`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Initialization`
- 外部类型：`Initialize`
- 外部类型：`Input`
- 外部类型：`It`
- 外部类型：`Likewise`
- 外部类型：`Limit`
- 外部类型：`Match`
- 外部类型：`MatchAny`
- 外部类型：`MatchAnyExcept`
- 外部类型：`MatchAnyN`
- 外部类型：`Name`
- 外部类型：`Namespace`
- 外部类型：`No`
- 外部类型：`Nope`
- 外部类型：`Note`
- 外部类型：`Otherwise`
- 外部类型：`Out`
- 外部类型：`PGresult`
- 外部类型：`PQExpBufferData`
- 外部类型：`PQescapeIdentifier`
- 外部类型：`Parse`
- 外部类型：`Printing`
- 外部类型：`Provide`
- 外部类型：`Query_for_list_of_schemas`
- 外部类型：`Readline`
- 外部类型：`Remember`
- 外部类型：`Reset`
- 外部类型：`Result`
- 外部类型：`Return`
- 外部类型：`Scan`
- 外部类型：`ScanKeywordCategories`
- 外部类型：`ScanKeywords`
- 外部类型：`SchemaQuery`
- 外部类型：`Second`
- 外部类型：`Selection`
- 外部类型：`Since`
- 外部类型：`Specify`
- 外部类型：`Standard`
- 外部类型：`Tail`
- 外部类型：`TailMatches`
- 外部类型：`These`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`Transfer`
- 外部类型：`Visibility`
- 外部类型：`Was`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Write`
- 外部类型：`Yes`
- 外部类型：`applies`
- 外部类型：`size_t`
- 外部类型：`with`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-8e80c116ac` → 本草稿移入 `cases/defect/auto-postgres-8e80c116ac/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
