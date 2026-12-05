# auto-postgres-5ba8d13ea1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9084a08a20539f7c8f9ab70121cff4fc17b1be02](https://github.com/postgres/postgres/commit/9084a08a20539f7c8f9ab70121cff4fc17b1be02) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9084a08a20539f7c8f9ab70121cff4fc17b1be02 (https://github.com/postgres/postgres/commit/9084a08a20539f7c8f9ab70121cff4fc17b1be02)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9084a08a20539f7c8f9ab70121cff4fc17b1be02 postgres_fdw: Prevent crashes on malformed remote query results :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3939,6 +3939,9 @@ get_remote_estimate(const char *sql, PGconn *conn,
 	if (PQresultStatus(res) != PGRES_TUPLES_OK)
 		pgfdw_report_error(res, conn, sql);
 
+	if (PQntuples(res) < 1 || PQnfields(res) != 1)
+		elog(ERROR, "unexpected result from remote EXPLAIN command");
+
 	/*
 	 * Extract cost numbers for topmost plan node.  Note we search for a left
 	 * paren from the end of the line to avoid being confused by other uses of
@@ -6695,6 +6698,10 @@ postgresImportForeignSchema(ImportForeignSchemaStmt *stmt, Oid serverOid)
 	if (PQresultStatus(res) != PGRES_TUPLES_OK)
 		pgfdw_report_error(res, conn, buf.data);
 
+	/* The query always returns eight columns, using NULLs as needed. */
+	if (PQnfields(res) != 8)
+		elog(ERROR, "unexpected result from remote schema import query");
+
 	/* Process results */
 	numrows = PQntuples(res);
 	/* note: incrementation of i happens in inner loop's while() test */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`pgfdw_report_error`
- 大写宏：`PGRES_TUPLES_OK`
- 外部类型：`Extract`
- 外部类型：`Note`
- 外部类型：`Process`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-5ba8d13ea1` → 本草稿移入 `cases/defect/auto-postgres-5ba8d13ea1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
