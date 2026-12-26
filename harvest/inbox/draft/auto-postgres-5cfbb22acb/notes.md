# auto-postgres-5cfbb22acb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#2ea5a7aa5b377c13fd8dd70e7cb978ebd2144638](https://github.com/postgres/postgres/commit/2ea5a7aa5b377c13fd8dd70e7cb978ebd2144638) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-26 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 36 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2ea5a7aa5b377c13fd8dd70e7cb978ebd2144638 (https://github.com/postgres/postgres/commit/2ea5a7aa5b377c13fd8dd70e7cb978ebd2144638)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 2（原始 PR diff 行 507；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2ea5a7aa5b377c13fd8dd70e7cb978ebd2144638 Speed up pg_upgrade get_rel_infos_query() processing :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -491,11 +491,17 @@ get_rel_infos_query(void)
 	initPQExpBuffer(&query);
 
 	/*
-	 * Create a CTE that collects OIDs of regular user tables and matviews,
+	 * Create a CTE that collects details of regular user tables and matviews,
 	 * but excluding toast tables and indexes.  We assume that relations with
 	 * OIDs >= FirstNormalObjectId belong to the user.  (That's probably
 	 * redundant with the namespace-name exclusions, but let's be safe.)
 	 *
+	 * We take care here to avoid joining to pg_namespace.  Outdated stats on
+	 * that table have been known to cause issues, and autovacuum doesn't
+	 * update these during pg_upgrade.  Instead, we cast relnamespace to
+	 * regnamespace then text, taking care to remove leading/trailing quotes
+	 * and to unescape any quotes from the namespace name.
+	 *
 	 * pg_largeobject contains user data that does not appear in pg_dump
 	 * output, so we have to copy that system table.  It's easiest to do that
 	 * by treating it as a user table.  We can do the same for
@@ -504,73 +510,64 @@ get_rel_infos_query(void)
 	 * by pg_largeobject_metadata.lomacl) changed its storage format in v16.
 	 */
 	appendPQExpBuffer(&query,
-					  "WITH regular_heap (reloid, indtable, toastheap) AS ( "
-					  "  SELECT c.oid, 0::oid, 0::oid "
-					  "  FROM pg_catalog.pg_class c JOIN pg_catalog.pg_namespace n "
-					  "         ON c.relnamespace = n.oid "
-					  "  WHERE relkind IN (" CppAsString2(RELKIND_RELATION) ", "
-					  CppAsString2(RELKIND_MATVIEW) "%s) AND "
+					  "WITH rt (reloid, toastheap, relname, reltablespace, relfilenode, nspname) AS ("
+					  "  SELECT * FROM ("
+					  "    SELECT"
+					  "      oid, reltoastrelid, relname, reltablespace, relfilenode,"
+					  "      replace(regexp_replace(relnamespace::regnamespace::text, '^\"|\"$', '', 'g'), '\"\"', '\"') AS nspname"
+					  "    FROM pg_catalog.pg_class"
+					  "    WHERE oid >= %u::pg_catalog.oid"
+					  "    AND relkind IN (" CppAsString2(RELKIND_RELATION) ", " CppAsString2(RELKIND_MATVIEW) "%s)"
+					  "  ) c"
 	/* exclude possible orphaned temp tables */
-					  "    ((n.nspname !~ '^pg_temp_' AND "
-					  "      n.nspname !~ '^pg_toast_temp_' AND "
-					  "      n.nspname NOT IN ('pg_catalog', 'information_schema', "
-					  "                        'binary_upgrade', 'pg_toast') AND "
-					  "      c.oid >= %u::pg_catalog.oid) OR "
-					  "     (n.nspname = 'pg_catalog' AND "
-					  "      relname IN ('pg_largeobject'%s) ))), ",
+					  "  WHERE nspname !~ '^pg_temp_' AND nspname !~ '^pg_toast_temp_'"
+					  "    AND nspname NOT IN ('pg_catalog', 'information_schema', 'binary_upgrade', 'pg_toast')"
+					  "  UNION ALL "
+					  "  SELECT oid, reltoastrelid, relname, reltablespace, relfilenode, 'pg_catalog'"
+					  "  FROM pg_catalog.pg_class"
+					  "  WHERE oid IN ('pg_catalog.pg_largeobject'::regclass%s)"
+					  ") ", FirstNormalObjectId,
 					  (user_opts.transfer_mode == TRANSFER_MODE_SWAP) ?
 					  ", " CppAsString2(RELKIND_SEQUENCE) : "",
-					  FirstNormalObjectId,
 					  (GET_MAJOR_VERSION(old_cluster.major_version) >= 1600) ?
-					  ", 'pg_largeobject_metadata'" : "");
-
-	/*
-	 * Add a CTE that collects OIDs of toast tables belonging to the tables
-	 * selected by the regular_heap CTE.  (We have to do this separately
-	 * because the namespace-name rules above don't work for toast tables.)
-	 */
-	appendPQExpBufferStr(&query,
-						 "  toast_heap (reloid, indtable, toastheap) AS ( "
-						 "  SELECT c.reltoastrelid, 0::oid, c.oid "
-						 "  FROM regular_heap JOIN pg_catalog.pg_class c "
-						 "      ON regular_heap.reloid = c.oid "
-						 "  WHERE c.reltoastrelid != 0), ");
-
-	/*
-	 * Add a CTE that collects OIDs of all valid indexes on the previously
-	 * selected tables.  We can ignore invalid indexes since pg_dump does.
-	 * Testing indisready is necessary in 9.2, and harmless in earlier/later
-	 * versions.
-	 */
-	appendPQExpBufferStr(&query,
-						 "  all_index (reloid, indtable, t
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`all_index`
- 外部函数：`appendPQExpBuffer`
- 外部函数：`appendPQExpBufferStr`
- 外部函数：`initPQExpBuffer`
- 外部函数：`pg_tablespace_location`
- 外部函数：`regular_heap`
- 外部函数：`toast_heap`
- 大写宏：`ALL`
- 大写宏：`AND`
- 大写宏：`CTE`
- 大写宏：`FROM`
- 大写宏：`GET_MAJOR_VERSION`
- 大写宏：`JOIN`
- 大写宏：`LEFT`
- 大写宏：`NOT`
- 大写宏：`OID`
- 大写宏：`ORDER`
- 大写宏：`OUTER`
- 大写宏：`RELKIND_MATVIEW`
- 大写宏：`RELKIND_RELATION`
- 大写宏：`RELKIND_SEQUENCE`
- 大写宏：`SELECT`
- 大写宏：`TRANSFER_MODE_SWAP`
- 大写宏：`UNION`
- 大写宏：`WHERE`
- 大写宏：`WITH`
- 外部类型：`Add`
- 外部类型：`And`
- 外部类型：`Create`
- 外部类型：`FirstNormalObjectId`
- 外部类型：`It`
- 外部类型：`Make`
- 外部类型：`OIDs`
- 外部类型：`Testing`
- 外部类型：`That`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-5cfbb22acb` → 本草稿移入 `cases/defect/auto-postgres-5cfbb22acb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
