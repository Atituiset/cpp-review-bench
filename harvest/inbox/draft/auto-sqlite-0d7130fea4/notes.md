# auto-sqlite-0d7130fea4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#077dcbfba70373ee9f8bb773fd69ed8564782afd](https://github.com/sqlite/sqlite/commit/077dcbfba70373ee9f8bb773fd69ed8564782afd) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #077dcbfba70373ee9f8bb773fd69ed8564782afd (https://github.com/sqlite/sqlite/commit/077dcbfba70373ee9f8bb773fd69ed8564782afd)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 51；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 077dcbfba70373ee9f8bb773fd69ed8564782afd Strengthen VACUUM's defense against maliciously corrupted schemas. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -45,10 +45,17 @@ static int execSql(sqlite3 *db, char **pzErrMsg, const char *zSql){
     ** corrupt the sqlite_schema.sql field with other kinds of statements
     ** then run VACUUM to get those statements to execute at inappropriate
     ** times.  Only rows from a SELECT are run, so that rows returned by
-    ** a corrupt INSERT...RETURNING cannot cause unbounded recursion. */
+    ** a corrupt INSERT...RETURNING cannot cause unbounded recursion.
+    ** SQLite always writes the schema text of tables and indexes with
+    ** exactly these prefixes, so anything else, such as a CREATE TRIGGER
+    ** or a CREATE VIRTUAL TABLE, comes from a corrupt schema. */
     if( bSelect
      && zSubSql
-     && (strncmp(zSubSql,"CRE",3)==0 || strncmp(zSubSql,"INS",3)==0)
+     && (strncmp(zSubSql,"CREATE TABLE ",13)==0
+         || strncmp(zSubSql,"CREATE INDEX ",13)==0
+         || strncmp(zSubSql,"CREATE UNIQUE INDEX ",20)==0
+         || strncmp(zSubSql,"INSERT INTO ",12)==0
+         || sqlite3FaultSim(601))
     ){
       rc = execSql(db, pzErrMsg, zSubSql);
       if( rc!=SQLITE_OK ) break;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fflush`
- 外部函数：`printf`
- 外部函数：`sqlite3SetString`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_strnicmp`
- 外部函数：`strncmp`
- 大写宏：`CRE`
- 大写宏：`CREATE`
- 大写宏：`INDEX`
- 大写宏：`INS`
- 大写宏：`INSERT`
- 大写宏：`RETURNING`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`TABLE`
- 大写宏：`VACUUM`
- 外部类型：`Historically`
- 外部类型：`Only`
- 外部类型：`The`
- 外部类型：`True`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0d7130fea4` → 本草稿移入 `cases/defect/auto-sqlite-0d7130fea4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
