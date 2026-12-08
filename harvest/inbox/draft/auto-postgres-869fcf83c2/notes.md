# auto-postgres-869fcf83c2

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b8868ea57ed879201964ff112549d5ac9becef36](https://github.com/postgres/postgres/commit/b8868ea57ed879201964ff112549d5ac9becef36) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 42 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b8868ea57ed879201964ff112549d5ac9becef36 (https://github.com/postgres/postgres/commit/b8868ea57ed879201964ff112549d5ac9becef36)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 6151；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b8868ea57ed879201964ff112549d5ac9becef36 postgres_fdw: Don't import statistics for non-ASCII column names when encodings differ. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -26,6 +26,7 @@
 #include "executor/instrument.h"
 #include "foreign/fdwapi.h"
 #include "funcapi.h"
+#include "mb/pg_wchar.h"
 #include "miscadmin.h"
 #include "nodes/makefuncs.h"
 #include "nodes/nodeFuncs.h"
@@ -609,6 +610,7 @@ static RemoteAttributeMapping *build_remattrmap(Relation relation, List *va_cols
 												int *p_attrcnt, StringInfo column_list);
 static void free_remattrmap(RemoteAttributeMapping *map, int len);
 static bool attname_in_list(const char *attname, List *va_cols);
+static bool attname_ascii_only(const char *attname);
 static int	remattrmap_cmp(const void *v1, const void *v2);
 static bool match_attrmap(PGresult *res,
 						  const char *local_schemaname,
@@ -5918,6 +5920,9 @@ fetch_remote_statistics(Relation relation,
 		/* Try to get attribute stats if needed. */
 		if (attrcnt > 0)
 		{
+			const char *remote_encoding = NULL;
+			const char *local_encoding = NULL;
+
 			/*
 			 * The fetch_attstats query sends COLLATE "C" to the remote
 			 * server; if it hasn't got it, fallback to sampling.
@@ -5931,6 +5936,57 @@ fetch_remote_statistics(Relation relation,
 				goto fetch_cleanup;
 			}
 
+			/*
+			 * If the remote server's encoding is unknown, fallback to
+			 * sampling.
+			 */
+			remote_encoding = PQparameterStatus(conn, "server_encoding");
+			if (remote_encoding == NULL)
+			{
+				ereport(WARNING,
+						errmsg("could not import statistics for foreign table \"%s.%s\" --- the encoding of foreign server \"%s\" is unknown",
+							   local_schemaname, local_relname,
+							   server->servername));
+				goto fetch_cleanup;
+			}
+
+			/*
+			 * When the fetch_attstats query is executed below, attribute
+			 * names come back encoded per client_encoding, which we set to
+			 * our own encoding in connection.c.  If any of them have
+			 * non-ASCII bytes and the remote server's encoding differs from
+			 * ours, that conversion isn't guaranteed to be one-to-one (e.g.
+			 * two distinct EUC_JP code points can both map to the same UTF8
+			 * one), so two differently-named remote columns could arrive with
+			 * identical bytes.  Also, even when that doesn't happen, remote
+			 * sorting of such columns with COLLATE "C" might still produce
+			 * different results than local sorting with strcmp().  Matching
+			 * statistics to columns by attribute name isn't safe then, so
+			 * fallback to sampling.  Note that plain ASCII names aren't at
+			 * risk: every server encoding we support is an ASCII-compatible
+			 * superset.
+			 */
+			local_encoding = GetDatabaseEncodingName();
+			if (strcmp(remote_encoding, local_encoding) != 0)
+				for (int mapidx = 0; mapidx < attrcnt; mapidx++)
+					if (!attname_ascii_only(remattrmap[mapidx].remote_attname))
+					{
+						ereport(WARNING,
+								errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
+								errmsg("could not import statistics for foreign table \"%s.%s\" --- unable to fetch attribute statistics for non-ASCII named column \"%s\" of remote table \"%s.%s\" because encoding \"%s\" of foreign server \"%s\" differs from local encoding \"%s\"",
+									   local_schemaname, local_relname,
+									   remattrmap[mapidx].remote_attname,
+									   remote_schemaname, remote_relname,
+									   remote_encoding, server->servername,
+									   local_encoding));
+						goto fetch_cleanup;
+					}
+
+			/* Sort the mappings by remote_attname if needed. */
+			if (attrcnt > 1)
+				qsort(remattrmap, attrcnt, sizeof(RemoteAttributeMapping),
+					  remattrmap_cmp);
+
 			/* Fetch attribute stats. */
 			remstats->att = attstats = fetch_attstats(conn,
 													  server_version_num,
@@ -6147,10 +6203,6 @@ build_remattrmap(Relation relation, List *va_cols,
 	}
 	appendStringInfoChar(column_list, ']');
 
-	/* Sort the mappings by remote_attname if needed. */
-	if (attrcnt > 1)
-		qsort(remattrmap, attrcnt, sizeof(RemoteAttributeMapping), remattrmap_cmp);
-
 	*p_attrcnt = attrcnt;
 	return remattrmap;
 }
@@ -6198,6 +6250,20 @@ attname_in_list(const 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendStringInfo`
- 外部函数：`appendStringInfoChar`
- 外部函数：`appendStringInfoString`
- 外部函数：`deparseStringLiteral`
- 外部函数：`elog`
- 外部函数：`initStringInfo`
- 外部函数：`lfirst`
- 外部函数：`pfree`
- 外部函数：`pgfdw_exec_query`
- 外部函数：`pgfdw_report_error`
- 外部函数：`qsort`
- 外部函数：`strVal`
- 外部函数：`strcmp`
- 大写宏：`AND`
- 大写宏：`ANY`
- 大写宏：`ATTSTATS_NUM_FIELDS`
- 大写宏：`COLLATE`
- 大写宏：`DESC`
- 大写宏：`DISTINCT`
- 大写宏：`ERROR`
- 大写宏：`FROM`
- 大写宏：`NIL`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`PGRES_TUPLES_OK`
- 大写宏：`SELECT`
- 大写宏：`WHERE`
- 外部类型：`AttrNumber`
- 外部类型：`Compare`
- 外部类型：`Elements`
- 外部类型：`Fetch`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`PGconn`
- 外部类型：`PGresult`
- 外部类型：`Postgres`
- 外部类型：`Range`
- 外部类型：`RemoteAttributeMapping`
- 外部类型：`RemoteAttributeMappings`
- 外部类型：`Sort`
- 外部类型：`StringInfo`
- 外部类型：`StringInfoData`
- 外部类型：`The`
- 外部类型：`Try`
- 外部类型：`Type`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-869fcf83c2` → 本草稿移入 `cases/defect/auto-postgres-869fcf83c2/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
