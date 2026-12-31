# auto-sqlite-a69294b380

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#a5414f962f6d8459b8d1e18768f7b228d6e9d578](https://github.com/sqlite/sqlite/commit/a5414f962f6d8459b8d1e18768f7b228d6e9d578) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 233 |
| 编译错误数（gcc syntax-only） | 99（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a5414f962f6d8459b8d1e18768f7b228d6e9d578 (https://github.com/sqlite/sqlite/commit/a5414f962f6d8459b8d1e18768f7b228d6e9d578)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 9（原始 PR diff 行 5080；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a5414f962f6d8459b8d1e18768f7b228d6e9d578 Have fts3 avoid infinite recursion when merging segments containing strategically corrupted records. Report [bugs:/info/ :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3302,6 +3302,11 @@ static int fts3SegmentMerge(
     ** fts3AllocateSegdirIdx() will merge the segments at level iLevel+1 to 
     ** a single iLevel+2 segment if necessary.  */
     assert( FTS3_SEGCURSOR_PENDING==-1 );
+    if( iLevel+1>=FTS3_SEGDIR_MAXLEVEL ){
+      /* This is only possible if the %_segdir table is corrupt. */
+      rc = FTS_CORRUPT_VTAB;
+      goto finished;
+    }
     iNewLevel = getAbsoluteLevel(p, iLangid, iIndex, iLevel+1);
     rc = fts3AllocateSegdirIdx(p, iLangid, iIndex, iLevel+1, &iIdx);
     bIgnoreEmpty = (iLevel!=FTS3_SEGCURSOR_PENDING) && (iNewLevel>iMaxLevel);
@@ -5077,7 +5082,11 @@ int sqlite3Fts3Incrmerge(Fts3Table *p, int nMerge, int nMin){
     if( nSeg<=0 ) break;
 
     assert( nMod<=0x7FFFFFFF );
-    if( iAbsLevel<0 || iAbsLevel>(nMod<<32) ){
+    if( iAbsLevel<0 || iAbsLevel>(nMod<<32) 
+     || (iAbsLevel % FTS3_SEGDIR_MAXLEVEL)==FTS3_SEGDIR_MAXLEVEL-1
+    ){
+      /* The %_segdir table or merge-hint is corrupt. In the third case, the
+      ** output level (iAbsLevel+1) would belong to a different index.  */
       rc = FTS_CORRUPT_VTAB;
       break;
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`aNode`
- 外部函数：`and`
- 外部函数：`assert`
- 外部函数：`assert_fts3_nc`
- 外部函数：`block`
- 外部函数：`buffer`
- 外部函数：`coalesce`
- 外部函数：`code`
- 外部函数：`count`
- 外部函数：`data`
- 外部函数：`database`
- 外部函数：`doclist`
- 外部函数：`field`
- 外部函数：`fts3EvalNearTrim`
- 外部函数：`fts3HashData`
- 外部函数：`fts3HashKey`
- 外部函数：`fts3HashKeysize`
- 外部函数：`fts3LogMerge`
- 外部函数：`fts3SegReaderIsRootOnly`
- 外部函数：`int`
- 外部函数：`level`
- 外部函数：`max`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`node`
- 外部函数：`prefix`
- 外部函数：`root`
- 外部函数：`safe`
- 外部函数：`segment`
- 外部函数：`set`
- 外部函数：`sqlite3Fts3DoclistPrev`
- 外部函数：`sqlite3Fts3FirstFilter`
- 外部函数：`sqlite3Fts3GetVarint`
- 外部函数：`sqlite3Fts3GetVarintU`
- 外部函数：`sqlite3Fts3Incrmerge`
- 外部函数：`sqlite3Fts3PrepareStmt`
- 外部函数：`sqlite3Fts3PutVarint`
- 外部函数：`sqlite3Fts3SegReaderCursor`
- 外部函数：`sqlite3Fts3VarintLen`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_null`
- 外部函数：`sqlite3_bind_parameter_count`
- 外部函数：`sqlite3_bind_text`
- 外部函数：`sqlite3_bind_value`
- 外部函数：`sqlite3_blob_bytes`
- 外部函数：`sqlite3_blob_close`
- 外部函数：`sqlite3_blob_open`
- 外部函数：`sqlite3_blob_read`
- 外部函数：`sqlite3_blob_reopen`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v3`
- 外部函数：`sqlite3_realloc64`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 外部函数：`start_block`
- 外部函数：`term`
- 外部函数：`the`
- 外部函数：`total`
- 外部函数：`xCmp`
- 大写宏：`AND`
- 大写宏：`ASC`
- 大写宏：`BETWEEN`
- 大写宏：`BINARY`
- 大写宏：`CORRUPT_DB`
- 大写宏：`DELETE`
- 大写宏：`DESC`
- 大写宏：`EOF`
- 大写宏：`EXISTS`
- 大写宏：`FAIL`
- 大写宏：`FROM`
- 大写宏：`FTS`
- 大写宏：`FTS3`
- 大写宏：`FTS3_MERGE_COUNT`
- 大写宏：`FTS3_NODE_CHUNKSIZE`
- 大写宏：`FTS3_NODE_CHUNK_THRESHOLD`
- 大写宏：`FTS3_SEGCURSOR_ALL`
- 大写宏：`FTS3_SEGCURSOR_PENDING`
- 大写宏：`FTS3_SEGDIR_MAXLEVEL`
- 大写宏：`FTS3_SEGDIR_PREFIXLEVEL_STR`
- 大写宏：`FTS3_SEGMENT_COLUMN_FILTER`
- 大写宏：`FTS3_SEGMENT_FIRST`
- 大写宏：`FTS3_SEGMENT_IGNORE_EMPTY`
- 大写宏：`FTS3_SEGMENT_PREFIX`
- 大写宏：`FTS3_SEGMENT_REQUIRE_POS`
- 大写宏：`FTS3_SEGMENT_SCAN`
- 大写宏：`FTS3_VARINT_MAX`
- 大写宏：`FTS4`
- 大写宏：`FTS_CORRUPT_VTAB`
- 大写宏：`GROUP`
- 大写宏：`HAVING`
- 大写宏：`INSERT`
- 大写宏：`INTO`
- 大写宏：`LARGEST_INT64`
- 大写宏：`LIMIT`
- 大写宏：`MIN`
- 大写宏：`NDEBUG`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`OUT`
- 大写宏：`REPLACE`
- 大写宏：`SELECT`
- 大写宏：`SET`
- 大写宏：`SMALLEST_INT64`
- 大写宏：`SQL`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PREPARE_FROM_DDL`
- 大写宏：`SQLITE_PREPARE_NO_VTAB`
- 大写宏：`SQLITE_PREPARE_PERSISTENT`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`SQL_CHOMP_SEGDIR`
- 大写宏：`SQL_DELETE_SEGDIR_ENTRY`
- 大写宏：`SQL_SEGMENT_IS_APPENDABLE`
- 大写宏：`SQL_SELECT_INDEXES`
- 大写宏：`SQL_SELECT_MXLEVEL`
- 大写宏：`SQL_SELECT_SEGDIR`
- 大写宏：`SQL_SHIFT_SEGDIR_ENTRY`
- 大写宏：`SQL_XXX`
- 大写宏：`UNION`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Absolute`
- 外部类型：`Access`
- 外部类型：`Add`
- 外部类型：`Advance`
- 外部类型：`All`
- 外部类型：`Allocate`
- 外部类型：`Allocated`
- 外部类型：`An`
- 外部类型：`And`
- 外部类型：`Append`
- 外部类型：`Array`
- 外部类型：`As`
- 外部类型：`Because`
- 外部类型：`Blob`
- 外部类型：`Block`
- 外部类型：`Both`
- 外部类型：`Buffer`
- 外部类型：`But`
- 外部类型：`Bytes`
- 外部类型：`Calculate`
- 外部类型：`Check`
- 外部类型：`Code`
- 外部类型：`Column`
- 外部类型：`Comparison`
- 外部类型：`Create`
- 外部类型：`Current`
- 外部类型：`Cursor`
- 外部类型：`Data`
- 外部类型：`Delete`
- 外部类型：`Doclist`
- 外部类型：`Estimate`
- 外部类型：`Figure`
- 外部类型：`Find`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Fts3HashElem`
- 外部类型：`Fts3MultiSegReader`
- 外部类型：`Fts3SegFilter`
- 外部类型：`Fts3SegReader`
- 外部类型：`Fts3Table`
- 外部类型：`Height`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Increase`
- 外部类型：`Index`
- 外部类型：`Instead`
- 外部类型：`It`
- 外部类型：`Iterator`
- 外部类型：`Language`
- 外部类型：`Largest`
- 外部类型：`Length`
- 外部类型：`Level`
- 外部类型：`List`
- 外部类型：`Loop`
- 外部类型：`Max`
- 外部类型：`Modify`
- 外部类型：`Move`
- 外部类型：`Multi`
- 外部类型：`Number`
- 外部类型：`One`
- 外部类型：`Or`
- 外部类型：`Otherwise`
- 外部类型：`Pending`
- 外部类型：`PendingList`
- 外部类型：`Pointer`
- 外部类型：`Prepare`
- 外部类型：`Prepared`
- 外部类型：`Previous`
- 外部类型：`Query`
- 外部类型：`Read`
- 外部类型：`Reader`
- 外部类型：`Required`
- 外部类型：`Restrictions`
- 外部类型：`Result`
- 外部类型：`Return`
- 外部类型：`Root`
- 外部类型：`Rowid`
- 外部类型：`Save`
- 外部类型：`See`
- 外部类型：`SegReader`
- 外部类型：`Segment`
- 外部类型：`SegmentNode`
- 外部类型：`SegmentWriter`
- 外部类型：`Set`
- 外部类型：`Similarly`
- 外部类型：`Size`
- 外部类型：`Statement`
- 外部类型：`Suffix`
- 外部类型：`Term`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`There`
- 外部类型：`These`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`True`
- 外部类型：`Unsorted`
- 外部类型：`Update`
- 外部类型：`Use`
- 外部类型：`Used`
- 外部类型：`Value`
- 外部类型：`Values`
- 外部类型：`Variables`
- 外部类型：`Virtual`
- 外部类型：`Write`
- 外部类型：`Zero`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-a69294b380` → 本草稿移入 `cases/defect/auto-sqlite-a69294b380/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
