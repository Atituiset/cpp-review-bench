# auto-sqlite-35462f9bfb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#9191c5ff8636ffec6551f95038c2975f102153c0](https://github.com/sqlite/sqlite/commit/9191c5ff8636ffec6551f95038c2975f102153c0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 51 |
| 编译错误数（gcc syntax-only） | 31（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9191c5ff8636ffec6551f95038c2975f102153c0 (https://github.com/sqlite/sqlite/commit/9191c5ff8636ffec6551f95038c2975f102153c0)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9191c5ff8636ffec6551f95038c2975f102153c0 Fix a one byte overread in fts5 that could occur when processing a corrupt database. Bug 30 of [bugs:/info/2026-12-18T12 :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4616,6 +4616,11 @@ static void fts5WriteAppendTerm(
       int n = nTerm;
       if( pPage->term.n ){
         n = 1 + fts5PrefixCompress(nMin, pPage->term.p, pTerm);
+        if( n>nTerm ){
+          /* This occurs only if terms are out of order. */
+          FTS5_CORRUPT_IDX(p);
+          return;
+        }
       }
       fts5WriteBtreeTerm(p, pWriter, n, pTerm);
       if( p->rc!=SQLITE_OK ) return;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fts5BufferSet`
- 外部函数：`fts5DataXXX`
- 外部函数：`fts5IndexPrepareStmt`
- 外部函数：`fts5WriteInit`
- 外部函数：`fts5_dri`
- 外部函数：`sqlite3Fts5BufferZero`
- 外部函数：`sqlite3Fts5IndexSync`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_null`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 外部函数：`structure`
- 大写宏：`AND`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`FTS5`
- 大写宏：`INSERT`
- 大写宏：`INTO`
- 大写宏：`NULL`
- 大写宏：`REPLACE`
- 大写宏：`SET`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Add`
- 外部类型：`Current`
- 外部类型：`Error`
- 外部类型：`First`
- 外部类型：`Fts5Config`
- 外部类型：`Fts5DlidxWriter`
- 外部类型：`Fts5Hash`
- 外部类型：`Fts5Index`
- 外部类型：`Fts5SegWriter`
- 外部类型：`Fts5Structure`
- 外部类型：`Hash`
- 外部类型：`If`
- 外部类型：`Leaf`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Rowid`
- 外部类型：`State`
- 外部类型：`The`
- 外部类型：`Total`
- 外部类型：`True`
- 外部类型：`Variables`
- 外部类型：`Virtual`
- 外部类型：`Writer`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-35462f9bfb` → 本草稿移入 `cases/defect/auto-sqlite-35462f9bfb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
