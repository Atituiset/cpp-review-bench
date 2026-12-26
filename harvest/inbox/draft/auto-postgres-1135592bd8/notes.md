# auto-postgres-1135592bd8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#8a2dc9a38fa17f09e75fcb58b39420579ae7b2f9](https://github.com/postgres/postgres/commit/8a2dc9a38fa17f09e75fcb58b39420579ae7b2f9) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-26 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8a2dc9a38fa17f09e75fcb58b39420579ae7b2f9 (https://github.com/postgres/postgres/commit/8a2dc9a38fa17f09e75fcb58b39420579ae7b2f9)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 258；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8a2dc9a38fa17f09e75fcb58b39420579ae7b2f9 pgstat: Fix session stats of connections not established yet :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -35,6 +35,7 @@ SessionEndType pgStatSessionEndCause = DISCONNECT_NORMAL;
 static int	pgStatXactCommit = 0;
 static int	pgStatXactRollback = 0;
 static PgStat_Counter pgLastSessionReportTime = 0;
+static bool pgStatSessionEstablished = false;
 
 
 /*
@@ -245,17 +246,21 @@ pgstat_report_connect(Oid dboid)
 
 	dbentry = pgstat_prep_database_pending(dboid);
 	dbentry->sessions++;
+
+	pgStatSessionEstablished = true;
 }
 
 /*
  * Notify the stats system of a disconnect.
+ *
+ * Skip backends that exit before pgstat_report_connect().
  */
 void
 pgstat_report_disconnect(Oid dboid)
 {
 	PgStat_StatDBEntry *dbentry;
 
-	if (!pgstat_should_report_connstat())
+	if (!pgstat_should_report_connstat() || !pgStatSessionEstablished)
 		return;
 
 	dbentry = pgstat_prep_database_pending(dboid);
@@ -359,11 +364,15 @@ pgstat_update_dbstats(TimestampTz ts)
 
 		/*
 		 * pgLastSessionReportTime is initialized to MyStartTimestamp by
-		 * pgstat_report_connect().
+		 * pgstat_report_connect().  A backend that fails before reaching that
+		 * point has no session time to report.
 		 */
-		TimestampDifference(pgLastSessionReportTime, ts, &secs, &usecs);
-		pgLastSessionReportTime = ts;
-		dbentry->session_time += (PgStat_Counter) secs * 1000000 + usecs;
+		if (pgStatSessionEstablished)
+		{
+			TimestampDifference(pgLastSessionReportTime, ts, &secs, &usecs);
+			pgLastSessionReportTime = ts;
+			dbentry->session_time += (PgStat_Counter) secs * 1000000 + usecs;
+		}
 		dbentry->active_time += pgStatActiveTime;
 		dbentry->idle_in_transaction_time += pgStatTransactionIdleTime;
 	}
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`pgstat_prep_pending_entry`
- 外部函数：`pgstat_report_connect`
- 大写宏：`B_BACKEND`
- 大写宏：`NULL`
- 大写宏：`PGSTAT_KIND_DATABASE`
- 外部类型：`InvalidOid`
- 外部类型：`MyBackendType`
- 外部类型：`MyDatabaseId`
- 外部类型：`MyStartTimestamp`
- 外部类型：`Notify`
- 外部类型：`Oid`
- 外部类型：`PgStat_Counter`
- 外部类型：`PgStat_EntryRef`
- 外部类型：`PgStat_StatDBEntry`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-1135592bd8` → 本草稿移入 `cases/defect/auto-postgres-1135592bd8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
