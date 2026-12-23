# auto-sqlite-6d31fde3ab

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#7e4e637d658a814dd8d5f3d0aa7a52d422428d45](https://github.com/sqlite/sqlite/commit/7e4e637d658a814dd8d5f3d0aa7a52d422428d45) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 48 |
| 编译错误数（gcc syntax-only） | 66（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7e4e637d658a814dd8d5f3d0aa7a52d422428d45 (https://github.com/sqlite/sqlite/commit/7e4e637d658a814dd8d5f3d0aa7a52d422428d45)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1669；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7e4e637d658a814dd8d5f3d0aa7a52d422428d45 FTS5 hardening for statements derived from the schema: Require the rank  :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1665,8 +1665,13 @@ static int fts5FilterMethod(
     rc = fts5CursorParseRank(pConfig, pCsr, pRank);
     if( rc==SQLITE_OK ){
       if( bOrderByRank ){
+        /* The sorter statement invokes the rank function directly, so
+        ** make sure it is an auxiliary function first.  */
         pCsr->ePlan = FTS5_PLAN_SORTED_MATCH;
-        rc = fts5CursorFirstSorted(pTab, pCsr, bDesc);
+        rc = fts5FindRankFunction(pCsr);
+        if( rc==SQLITE_OK ){
+          rc = fts5CursorFirstSorted(pTab, pCsr, bDesc);
+        }
       }else{
         pCsr->ePlan = FTS5_PLAN_MATCH;
         rc = fts5CursorFirst(pTab, pCsr, bDesc);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fts5CsrNewrow`
- 外部函数：`fts5GetVarint32`
- 外部函数：`memset`
- 外部函数：`s`
- 外部函数：`sqlite3Fts5ConfigErrmsg`
- 外部函数：`sqlite3Fts5ConfigParseRank`
- 外部函数：`sqlite3Fts5ExprEof`
- 外部函数：`sqlite3Fts5ExprFirst`
- 外部函数：`sqlite3Fts5ExprPhraseCount`
- 外部函数：`sqlite3Fts5Strndup`
- 外部函数：`sqlite3_column_blob`
- 外部函数：`sqlite3_column_bytes`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v3`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_value_type`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`ASC`
- 大写宏：`DESC`
- 大写宏：`FROM`
- 大写宏：`FTS5_DEFAULT_RANK`
- 大写宏：`MATCH`
- 大写宏：`ORDER`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PREPARE_PERSISTENT`
- 大写宏：`SQLITE_ROW`
- 大写宏：`TODO`
- 外部类型：`And`
- 外部类型：`But`
- 外部类型：`Copy`
- 外部类型：`Fts5Config`
- 外部类型：`Fts5Cursor`
- 外部类型：`Fts5Expr`
- 外部类型：`Fts5FullTable`
- 外部类型：`Fts5Sorter`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`SQLite`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-6d31fde3ab` → 本草稿移入 `cases/defect/auto-sqlite-6d31fde3ab/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
