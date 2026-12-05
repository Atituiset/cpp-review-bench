# auto-sqlite-a88f3d7607

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#aa8ecca9f62558ac5af1bc5e6f684eac35071958](https://github.com/sqlite/sqlite/commit/aa8ecca9f62558ac5af1bc5e6f684eac35071958) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 18 |
| 编译错误数（gcc syntax-only） | 42（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #aa8ecca9f62558ac5af1bc5e6f684eac35071958 (https://github.com/sqlite/sqlite/commit/aa8ecca9f62558ac5af1bc5e6f684eac35071958)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT aa8ecca9f62558ac5af1bc5e6f684eac35071958 Fix a memory leak in the csv extension when a CSV file cannot be opened. [bugs:6a78b2d95e|Bug report 2026-12-04T18:56:43 :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -721,11 +721,12 @@ static int csvtabOpen(sqlite3_vtab *p, sqlite3_vtab_cursor **ppCursor){
   memset(pCur, 0, nByte);
   pCur->azVal = (char**)&pCur[1];
   pCur->aLen = (i64*)&pCur->azVal[pTab->nCol];
-  *ppCursor = &pCur->base;
   if( csv_reader_open(&pCur->rdr, pTab->zFilename, pTab->zData) ){
     csv_xfer_error(pTab, &pCur->rdr);
+    sqlite3_free(pCur);
     return SQLITE_ERROR;
   }
+  *ppCursor = &pCur->base;
   return SQLITE_OK;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fclose`
- 外部函数：`fopen`
- 外部函数：`memset`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_vsnprintf`
- 外部函数：`strlen`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`CSV`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_OK`
- 外部类型：`Base`
- 外部类型：`Bit`
- 外部类型：`CsvReader`
- 外部类型：`CsvTable`
- 外部类型：`Must`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Offset`
- 外部类型：`Raw`
- 外部类型：`Read`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-a88f3d7607` → 本草稿移入 `cases/defect/auto-sqlite-a88f3d7607/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
