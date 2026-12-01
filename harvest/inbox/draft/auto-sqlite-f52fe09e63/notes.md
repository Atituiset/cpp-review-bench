# auto-sqlite-f52fe09e63

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#a5c32159d460dc7180d5d31edebd12da508ee056](https://github.com/sqlite/sqlite/commit/a5c32159d460dc7180d5d31edebd12da508ee056) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 34 |
| 编译错误数（gcc syntax-only） | 19（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a5c32159d460dc7180d5d31edebd12da508ee056 (https://github.com/sqlite/sqlite/commit/a5c32159d460dc7180d5d31edebd12da508ee056)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 3595；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a5c32159d460dc7180d5d31edebd12da508ee056 Fix another small buffer overrun in fts5 when processing corrupt records. Issue 3 from report [bugs:/info/2026-12-01T10: :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3592,12 +3592,11 @@ static void fts5PoslistOffsetsCallback(
 }
 
 static void fts5PoslistFilterCallback(
-  Fts5Index *pUnused,
+  Fts5Index *p,
   void *pContext, 
   const u8 *pChunk, int nChunk
 ){
   PoslistCallbackCtx *pCtx = (PoslistCallbackCtx*)pContext;
-  UNUSED_PARAM(pUnused);
   assert_nc( nChunk>=0 );
   if( nChunk>0 ){
     /* Search through to find the first varint with value 1. This is the
@@ -3631,6 +3630,10 @@ static void fts5PoslistFilterCallback(
           pCtx->eState = 2;
         }else{
           fts5FastGetVarint32(pChunk, i, iCol);
+          if( i>nChunk ){
+            FTS5_CORRUPT_IDX(p);
+            break; 
+          }
           pCtx->eState = fts5IndexColsetTest(pCtx->pColset, iCol);
           if( pCtx->eState ){
             fts5BufferSafeAppendBlob(pCtx->pBuf, &pChunk[iStart], i-iStart);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_nc`
- 外部函数：`fts5DataXXX`
- 外部函数：`fts5FastGetVarint32`
- 外部函数：`memcpy`
- 外部函数：`sqlite3Fts5IndexSync`
- 外部函数：`structure`
- 大写宏：`AND`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`INSERT`
- 大写宏：`NULL`
- 大写宏：`SET`
- 大写宏：`UNUSED_PARAM`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Current`
- 外部类型：`Error`
- 外部类型：`Fts5Colset`
- 外部类型：`Fts5Config`
- 外部类型：`Fts5Hash`
- 外部类型：`Fts5Index`
- 外部类型：`Fts5Structure`
- 外部类型：`Hash`
- 外部类型：`Leaf`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`PoslistCallbackCtx`
- 外部类型：`Rowid`
- 外部类型：`Search`
- 外部类型：`State`
- 外部类型：`This`
- 外部类型：`Total`
- 外部类型：`True`
- 外部类型：`Variables`
- 外部类型：`Virtual`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-f52fe09e63` → 本草稿移入 `cases/defect/auto-sqlite-f52fe09e63/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
