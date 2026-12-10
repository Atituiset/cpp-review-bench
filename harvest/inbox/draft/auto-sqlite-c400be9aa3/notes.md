# auto-sqlite-c400be9aa3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#28836e00ce1559d16cc9594513c5596a124061f9](https://github.com/sqlite/sqlite/commit/28836e00ce1559d16cc9594513c5596a124061f9) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 72（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #28836e00ce1559d16cc9594513c5596a124061f9 (https://github.com/sqlite/sqlite/commit/28836e00ce1559d16cc9594513c5596a124061f9)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 11570；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 28836e00ce1559d16cc9594513c5596a124061f9 Fix an assert() failure in vec1 when querying a table that has never been written to with an index of type {index:"flat" :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -11567,7 +11567,10 @@ static int vec1FilterMethod(
     }
 
     if( rc==SQLITE_OK ){
-      if( (pTab->mod.hdr.flags & VEC1_MODEL_INDEX)==0 ){
+      if( (pTab->mod.hdr.flags & VEC1_MODEL_INDEX)==0 || pTab->cfg.nElem==0 ){
+        /* If there is no index in %_idx, or if the table does not yet have
+        ** a vector size (and so must be completely empty), just do a regular
+        ** SQL scan of the %_base table. */
         rc = vec1QueryToSql(pCsr);
         assert( pCsr->pQuery==0 );
         assert( pCsr->bSqlNNQuery );
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`s`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_double`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_text`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_errcode`
- 外部函数：`sqlite3_str_finish`
- 外部函数：`sqlite3_str_new`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`AND`
- 大写宏：`FROM`
- 大写宏：`LIMIT`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_BLOB`
- 大写宏：`SQLITE_FLOAT`
- 大写宏：`SQLITE_INTEGER`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`WHERE`
- 外部类型：`Vec1Csr`
- 外部类型：`Vec1Filter`
- 外部类型：`Vec1Query`
- 外部类型：`Vec1Tab`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-c400be9aa3` → 本草稿移入 `cases/defect/auto-sqlite-c400be9aa3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
