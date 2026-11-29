# auto-sqlite-04a97429c8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0d7d5743dfba0913c9557d70e420766ae2272896](https://github.com/sqlite/sqlite/commit/0d7d5743dfba0913c9557d70e420766ae2272896) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 126 |
| 编译错误数（gcc syntax-only） | 65（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0d7d5743dfba0913c9557d70e420766ae2272896 (https://github.com/sqlite/sqlite/commit/0d7d5743dfba0913c9557d70e420766ae2272896)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 5869；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0d7d5743dfba0913c9557d70e420766ae2272896 Fix an fts3 problem involving a NOT query, the offsets() function, and a row with docid=0. Report [bugs:/info/2026-11-27 :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5866,9 +5866,11 @@ int sqlite3Fts3MsrCancel(Fts3Cursor *pCsr, Fts3Expr *pExpr){
   if( pExpr->bEof==0 ){
     i64 iDocid = pExpr->iDocid;
     fts3EvalRestart(pCsr, pExpr, &rc);
-    while( rc==SQLITE_OK && pExpr->iDocid!=iDocid ){
-      fts3EvalNextRow(pCsr, pExpr, &rc);
-      if( pExpr->bEof ) rc = FTS_CORRUPT_VTAB;
+    if( rc==SQLITE_OK ){
+      do {
+        fts3EvalNextRow(pCsr, pExpr, &rc);
+        if( pExpr->bEof ) rc = FTS_CORRUPT_VTAB;
+      }while( rc==SQLITE_OK && pExpr->iDocid!=iDocid );
     }
   }
   return rc;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_fts3_nc`
- 外部函数：`containing`
- 外部函数：`db`
- 外部函数：`defined`
- 外部函数：`fts3DoclistOrMerge`
- 外部函数：`fts3EvalNearTrim`
- 外部函数：`fts3GetDeltaVarint3`
- 外部函数：`fts3GetVarint32`
- 外部函数：`fts3PutDeltaVarint3`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`query`
- 外部函数：`required`
- 外部函数：`right`
- 外部函数：`sqlite3Fts3MsrIncrNext`
- 外部函数：`sqlite3Fts3MsrIncrRestart`
- 外部函数：`sqlite3Fts3MsrIncrStart`
- 外部函数：`sqlite3Fts3SegReaderFinish`
- 外部函数：`sqlite3Fts3SegReaderStart`
- 外部函数：`sqlite3Fts3SegReaderStep`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`testcase`
- 外部函数：`than`
- 大写宏：`AND`
- 大写宏：`ASC`
- 大写宏：`DESC`
- 大写宏：`EOF`
- 大写宏：`FTS`
- 大写宏：`FTS3`
- 大写宏：`FTS3_BUFFER_PADDING`
- 大写宏：`FTS3_SEGMENT_COLUMN_FILTER`
- 大写宏：`FTS3_SEGMENT_FIRST`
- 大写宏：`FTS3_SEGMENT_IGNORE_EMPTY`
- 大写宏：`FTS3_SEGMENT_PREFIX`
- 大写宏：`FTS3_SEGMENT_REQUIRE_POS`
- 大写宏：`FTS3_VARINT_MAX`
- 大写宏：`FTSQUERY_AND`
- 大写宏：`FTSQUERY_NEAR`
- 大写宏：`FTSQUERY_NOT`
- 大写宏：`FTSQUERY_OR`
- 大写宏：`FTSQUERY_PHRASE`
- 大写宏：`FTS_CORRUPT_VTAB`
- 大写宏：`GETVARINT_INIT`
- 大写宏：`GETVARINT_STEP`
- 大写宏：`LHS`
- 大写宏：`OUT`
- 大写宏：`POS_COLUMN`
- 大写宏：`POS_END`
- 大写宏：`RHS`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_TEST`
- 外部类型：`Add`
- 外部类型：`Advance`
- 外部类型：`As`
- 外部类型：`At`
- 外部类型：`But`
- 外部类型：`Check`
- 外部类型：`Column`
- 外部类型：`Cursor`
- 外部类型：`Determine`
- 外部类型：`Distance`
- 外部类型：`Docid`
- 外部类型：`End`
- 外部类型：`Error`
- 外部类型：`Except`
- 外部类型：`Expr`
- 外部类型：`For`
- 外部类型：`Fts3Cursor`
- 外部类型：`Fts3Doclist`
- 外部类型：`Fts3Expr`
- 外部类型：`Fts3MultiSegReader`
- 外部类型：`Fts3Phrase`
- 外部类型：`Fts3PhraseToken`
- 外部类型：`Fts3SegFilter`
- 外部类型：`Fts3Table`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Iterator`
- 外部类型：`Keep`
- 外部类型：`Largest`
- 外部类型：`Left`
- 外部类型：`Length`
- 外部类型：`List`
- 外部类型：`Load`
- 外部类型：`Loop`
- 外部类型：`Malloced`
- 外部类型：`Maximum`
- 外部类型：`Merge`
- 外部类型：`Neither`
- 外部类型：`Never`
- 外部类型：`Normally`
- 外部类型：`Number`
- 外部类型：`Object`
- 外部类型：`Output`
- 外部类型：`Phrase`
- 外部类型：`Pointer`
- 外部类型：`Preallocated`
- 外部类型：`Previous`
- 外部类型：`Refuse`
- 外部类型：`Return`
- 外部类型：`Right`
- 外部类型：`Save`
- 外部类型：`Search`
- 外部类型：`Seg`
- 外部类型：`Segment`
- 外部类型：`Set`
- 外部类型：`Similar`
- 外部类型：`Size`
- 外部类型：`Skip`
- 外部类型：`So`
- 外部类型：`Specific`
- 外部类型：`Table`
- 外部类型：`TermSelect`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`This`
- 外部类型：`Token`
- 外部类型：`TokenDoclist`
- 外部类型：`True`
- 外部类型：`Use`
- 外部类型：`Used`
- 外部类型：`Virtual`
- 外部类型：`We`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-04a97429c8` → 本草稿移入 `cases/defect/auto-sqlite-04a97429c8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
