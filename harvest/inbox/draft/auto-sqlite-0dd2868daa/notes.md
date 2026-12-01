# auto-sqlite-0dd2868daa

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#9f51a81f8b388448425094dd7d952ac5e329b4d9](https://github.com/sqlite/sqlite/commit/9f51a81f8b388448425094dd7d952ac5e329b4d9) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 89 |
| 编译错误数（gcc syntax-only） | 389（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9f51a81f8b388448425094dd7d952ac5e329b4d9 (https://github.com/sqlite/sqlite/commit/9f51a81f8b388448425094dd7d952ac5e329b4d9)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 3288；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9f51a81f8b388448425094dd7d952ac5e329b4d9 Fix a UAF that could be triggered in rtree by a corrupt database. Issue 7 of report [bugs:/info/2026-12-01T10:50:37Z | 2 :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2918,6 +2918,10 @@ static int rtreeInsertCell(
   int rc = SQLITE_OK;
   if( iHeight>0 ){
     RtreeNode *pChild = nodeHashLookup(pRtree, pCell->iRowid);
+    RtreeNode *p;
+    for(p=pNode; p; p=p->pParent){
+      if( p==pChild ) return SQLITE_CORRUPT_VTAB;
+    }
     if( pChild ){
       nodeRelease(pRtree, pChild->pParent);
       nodeReference(pNode);
@@ -3285,7 +3289,7 @@ static int rtreeUpdate(
   ** record to delete from the r-tree table. The following block does
   ** just that.
   */
-  if( sqlite3_value_type(aData[0])!=SQLITE_NULL ){
+  if( rc==SQLITE_OK && sqlite3_value_type(aData[0])!=SQLITE_NULL ){
     rc = rtreeDeleteRowid(pRtree, sqlite3_value_int64(aData[0]));
   }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__builtin_bswap32`
- 外部函数：`__builtin_bswap64`
- 外部函数：`_byteswap_uint64`
- 外部函数：`_byteswap_ulong`
- 外部函数：`assert`
- 外部函数：`cellMargin`
- 外部函数：`cellOverlap`
- 外部函数：`defined`
- 外部函数：`int`
- 外部函数：`memcpy`
- 外部函数：`memmove`
- 外部函数：`memset`
- 外部函数：`references`
- 外部函数：`sqlite3Get8byte`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_null`
- 外部函数：`sqlite3_blob_bytes`
- 外部函数：`sqlite3_blob_close`
- 外部函数：`sqlite3_blob_open`
- 外部函数：`sqlite3_blob_read`
- 外部函数：`sqlite3_blob_reopen`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_last_insert_rowid`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_value_int64`
- 外部函数：`sqlite3_value_type`
- 外部函数：`testcase`
- 外部函数：`xSetMapping`
- 大写宏：`CORRUPT_DB`
- 大写宏：`NULL`
- 大写宏：`OUT`
- 大写宏：`ROWID`
- 大写宏：`SQL`
- 大写宏：`SQLITE_AMALGAMATION`
- 大写宏：`SQLITE_CORRUPT_VTAB`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_RTREE_INT_ONLY`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`WITHOUT`
- 外部类型：`Acquired`
- 外部类型：`Adjust`
- 外部类型：`Allocate`
- 外部类型：`Before`
- 外部类型：`Bounding`
- 外部类型：`Break`
- 外部类型：`But`
- 外部类型：`Cell`
- 外部类型：`Check`
- 外部类型：`Current`
- 外部类型：`Delete`
- 外部类型：`Either`
- 外部类型：`Ensure`
- 外部类型：`Find`
- 外部类型：`First`
- 外部类型：`Gutman`
- 外部类型：`Height`
- 外部类型：`High`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Index`
- 外部类型：`It`
- 外部类型：`Its`
- 外部类型：`Leaf`
- 外部类型：`Maximum`
- 外部类型：`No`
- 外部类型：`Node`
- 外部类型：`Obtain`
- 外部类型：`Otherwise`
- 外部类型：`RTree`
- 外部类型：`Re`
- 外部类型：`Release`
- 外部类型：`Remove`
- 外部类型：`Return`
- 外部类型：`Root`
- 外部类型：`Rtree`
- 外部类型：`RtreeCell`
- 外部类型：`RtreeCoord`
- 外部类型：`RtreeNode`
- 外部类型：`Selected`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`This`
- 外部类型：`Tree`
- 外部类型：`Used`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0dd2868daa` → 本草稿移入 `cases/defect/auto-sqlite-0dd2868daa/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
