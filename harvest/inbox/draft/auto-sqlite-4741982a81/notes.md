# auto-sqlite-4741982a81

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#49ddb711209327dbbecca5e57112245379470223](https://github.com/sqlite/sqlite/commit/49ddb711209327dbbecca5e57112245379470223) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 30 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #49ddb711209327dbbecca5e57112245379470223 (https://github.com/sqlite/sqlite/commit/49ddb711209327dbbecca5e57112245379470223)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2299；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 49ddb711209327dbbecca5e57112245379470223 Keep the DQS quirk disabled while resolving names in views and triggers during :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2296,7 +2296,6 @@ static void renameTableTest(
     u64 flags = db->flags;
     if( bNoDQS ) db->flags &= ~(SQLITE_DqsDML|SQLITE_DqsDDL);
     rc = renameParseSql(&sParse, zDb, db, zInput, bTemp);
-    db->flags = flags;
     if( rc==SQLITE_OK ){
       if( isLegacy==0 && sParse.pNewTable && IsView(sParse.pNewTable) ){
         NameContext sNC;
@@ -2320,6 +2319,7 @@ static void renameTableTest(
         }
       }
     }
+    db->flags = flags;
 
     if( rc!=SQLITE_OK && zWhen && !sqlite3WritableSchema(db) ){
       /* Output case A */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3FindDbName`
- 外部函数：`sqlite3ParseObjectInit`
- 外部函数：`sqlite3RunParser`
- 外部函数：`sqlite3StrNICmp`
- 外部函数：`sqlite3Strlen30`
- 外部函数：`sqlite3WritableSchema`
- 外部函数：`strstr`
- 外部函数：`testcase`
- 大写宏：`CREATE`
- 大写宏：`NEVER`
- 大写宏：`PARSE_MODE_RENAME`
- 大写宏：`SQL`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 外部类型：`Database`
- 外部类型：`Ensure`
- 外部类型：`Memory`
- 外部类型：`Name`
- 外部类型：`NameContext`
- 外部类型：`Next`
- 外部类型：`Output`
- 外部类型：`Parse`
- 外部类型：`RenameToken`
- 外部类型：`SQLITE_Comments`
- 外部类型：`SQLITE_DqsDDL`
- 外部类型：`SQLITE_DqsDML`
- 外部类型：`The`
- 外部类型：`Token`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-4741982a81` → 本草稿移入 `cases/defect/auto-sqlite-4741982a81/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
