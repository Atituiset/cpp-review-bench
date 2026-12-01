# auto-sqlite-d90d3d72cf

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#2e39bda0a9131a0b9972af0b5df23e2a62a64707](https://github.com/sqlite/sqlite/commit/2e39bda0a9131a0b9972af0b5df23e2a62a64707) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 38 |
| 编译错误数（gcc syntax-only） | 21（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2e39bda0a9131a0b9972af0b5df23e2a62a64707 (https://github.com/sqlite/sqlite/commit/2e39bda0a9131a0b9972af0b5df23e2a62a64707)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 3586；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2e39bda0a9131a0b9972af0b5df23e2a62a64707 Fix another minor buffer overrun in fts5. This time dealing with corrupt detail=column records. Issue 4 of report [bugs: :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3549,14 +3549,6 @@ struct PoslistCallbackCtx {
   int eState;                     /* See above */
 };
 
-typedef struct PoslistOffsetsCtx PoslistOffsetsCtx;
-struct PoslistOffsetsCtx {
-  Fts5Buffer *pBuf;               /* Append to this buffer */
-  Fts5Colset *pColset;            /* Restrict matches to this column */
-  int iRead;
-  int iWrite;
-};
-
 /*
 ** TODO: Make this more efficient!
 */
@@ -3568,24 +3560,52 @@ static int fts5IndexColsetTest(Fts5Colset *pColset, int iCol){
   return 0;
 }
 
+
+/*
+** pCtx->iRead and pCtx->iWrite hold the last column number read from the
+** input and written to the output, respectively. They carry the state
+** across calls, since a list may be split over more than one chunk.
+*/
+typedef struct PoslistOffsetsCtx PoslistOffsetsCtx;
+struct PoslistOffsetsCtx {
+  Fts5Buffer *pBuf;               /* Append to this buffer */
+  Fts5Colset *pColset;            /* Restrict matches to this column */
+  i64 iRead;                      /* Last column value read */
+  i64 iWrite;                     /* Last column value output */
+};
+
+/*
+** This is an fts5ChunkIterate() callback used by fts5SegiterPoslist() to
+** filter the position list of a detail=column table according to a
+** column-set. pContext points to a PoslistOffsetsCtx object.
+**
+** For a detail=column table, the "position list" is a list of the columns
+** in which the term appears. Each column number is stored as a varint
+** equal to 2 plus the difference between it and the previous column
+** number in the list (or 0, for the first entry). Each call to this
+** function processes one chunk (nChunk bytes at pChunk) of the list.
+*/
 static void fts5PoslistOffsetsCallback(
-  Fts5Index *pUnused, 
+  Fts5Index *p, 
   void *pContext, 
   const u8 *pChunk, int nChunk
 ){
   PoslistOffsetsCtx *pCtx = (PoslistOffsetsCtx*)pContext;
-  UNUSED_PARAM(pUnused);
   assert_nc( nChunk>=0 );
   if( nChunk>0 ){
+    int nCol = p->pConfig->nCol;
     int i = 0;
     while( i<nChunk ){
-      int iVal;
+      u32 iVal;
       i += fts5GetVarint32(&pChunk[i], iVal);
-      iVal += pCtx->iRead - 2;
-      pCtx->iRead = iVal;
-      if( fts5IndexColsetTest(pCtx->pColset, iVal) ){
-        fts5BufferSafeAppendVarint(pCtx->pBuf, iVal + 2 - pCtx->iWrite);
-        pCtx->iWrite = iVal;
+      pCtx->iRead += ((i64)iVal - 2);
+      if( i>nChunk || iVal<2 || pCtx->iRead>=nCol ){
+        FTS5_CORRUPT_IDX(p);
+        break;
+      }
+      if( fts5IndexColsetTest(pCtx->pColset, pCtx->iRead) ){
+        fts5BufferSafeAppendVarint(pCtx->pBuf, pCtx->iRead + 2 - pCtx->iWrite);
+        pCtx->iWrite = pCtx->iRead;
       }
     }
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_nc`
- 外部函数：`fts5DataXXX`
- 外部函数：`fts5GetVarint32`
- 外部函数：`sqlite3Fts5IndexSync`
- 外部函数：`sqlite3Fts5PutVarint`
- 外部函数：`structure`
- 大写宏：`AND`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`INSERT`
- 大写宏：`NULL`
- 大写宏：`SET`
- 大写宏：`TODO`
- 大写宏：`UNUSED_PARAM`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Append`
- 外部类型：`Current`
- 外部类型：`Error`
- 外部类型：`Fts5Buffer`
- 外部类型：`Fts5Colset`
- 外部类型：`Fts5Config`
- 外部类型：`Fts5Hash`
- 外部类型：`Fts5Index`
- 外部类型：`Fts5Structure`
- 外部类型：`Hash`
- 外部类型：`Leaf`
- 外部类型：`Make`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Restrict`
- 外部类型：`Rowid`
- 外部类型：`See`
- 外部类型：`State`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d90d3d72cf` → 本草稿移入 `cases/defect/auto-sqlite-d90d3d72cf/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
