# auto-postgres-8edb73b4a8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#c41e82e29c264a6daeef9ac835050c3de730cbca](https://github.com/postgres/postgres/commit/c41e82e29c264a6daeef9ac835050c3de730cbca) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-27 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 29 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c41e82e29c264a6daeef9ac835050c3de730cbca (https://github.com/postgres/postgres/commit/c41e82e29c264a6daeef9ac835050c3de730cbca)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 268；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c41e82e29c264a6daeef9ac835050c3de730cbca Don't rely on {0} to zero pad :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -43,13 +43,19 @@
 /*
  * A block reference table keeps track of the status of each relation
  * fork individually.
+ *
+ * This structure must not contain any padding bytes, because it is passed by
+ * value into SH_HASH_KEY/SH_EQUAL.
  */
 typedef struct BlockRefTableKey
 {
 	RelFileLocator rlocator;
 	ForkNumber	forknum;
 } BlockRefTableKey;
 
+static_assert(sizeof(BlockRefTableKey) == sizeof(RelFileLocator) + sizeof(ForkNumber),
+			  "BlockRefTableKey must not have padding");
+
 /*
  * We could need to store data either for a relation in which only a
  * tiny fraction of the blocks have been modified or for a relation in
@@ -265,7 +271,7 @@ BlockRefTableSetLimitBlock(BlockRefTable *brtab,
 						   BlockNumber limit_block)
 {
 	BlockRefTableEntry *brtentry;
-	BlockRefTableKey key = {0}; /* make sure any padding is zero */
+	BlockRefTableKey key = {0};
 	bool		found;
 
 	memcpy(&key.rlocator, rlocator, sizeof(RelFileLocator));
@@ -300,7 +306,7 @@ BlockRefTableMarkBlockModified(BlockRefTable *brtab,
 							   BlockNumber blknum)
 {
 	BlockRefTableEntry *brtentry;
-	BlockRefTableKey key = {0}; /* make sure any padding is zero */
+	BlockRefTableKey key = {0};
 	bool		found;
 #ifndef FRONTEND
 	MemoryContext oldcontext = MemoryContextSwitchTo(brtab->mcxt);
@@ -340,7 +346,7 @@ BlockRefTableEntry *
 BlockRefTableGetEntry(BlockRefTable *brtab, const RelFileLocator *rlocator,
 					  ForkNumber forknum, BlockNumber *limit_block)
 {
-	BlockRefTableKey key = {0}; /* make sure any padding is zero */
+	BlockRefTableKey key = {0};
 	BlockRefTableEntry *entry;
 
 	Assert(limit_block != NULL);
@@ -497,7 +503,7 @@ WriteBlockRefTable(BlockRefTable *brtab,
 
 		/* Extract entries into serializable format and sort them. */
 		sdata =
-			palloc_array(BlockRefTableSerializedEntry, brtab->hash->members);
+			palloc0_array(BlockRefTableSerializedEntry, brtab->hash->members);
 		blockreftable_start_iterate(brtab->hash, &it);
 		while ((brtentry = blockreftable_iterate(brtab->hash, &it)) != NULL)
 		{
@@ -521,7 +527,7 @@ WriteBlockRefTable(BlockRefTable *brtab,
 		for (i = 0; i < brtab->hash->members; ++i)
 		{
 			BlockRefTableSerializedEntry *sentry = &sdata[i];
-			BlockRefTableKey key = {0}; /* make sure any padding is zero */
+			BlockRefTableKey key = {0};
 			unsigned	j;
 
 			/* Write the serialized entry itself. */
@@ -616,14 +622,16 @@ BlockRefTableReaderNextRelation(BlockRefTableReader *reader,
 								BlockNumber *limit_block)
 {
 	BlockRefTableSerializedEntry sentry;
-	BlockRefTableSerializedEntry zentry = {0};
+	BlockRefTableSerializedEntry zentry;
 
 	/*
 	 * Sanity check: caller must read all blocks from all chunks before moving
 	 * on to the next relation.
 	 */
 	Assert(reader->total_chunks == reader->consumed_chunks);
 
+	memset(&zentry, 0, sizeof(zentry));
+
 	/* Read serialized entry. */
 	BlockRefTableRead(reader, &sentry,
 					  sizeof(BlockRefTableSerializedEntry));
@@ -856,6 +864,7 @@ BlockRefTableWriteEntry(BlockRefTableWriter *writer, BlockRefTableEntry *entry)
 	unsigned	j;
 
 	/* Convert to serialized entry format. */
+	memset(&sentry, 0, sizeof(sentry));
 	sentry.rlocator = entry->key.rlocator;
 	sentry.forknum = entry->key.forknum;
 	sentry.limit_block = entry->limit_block;
@@ -1322,10 +1331,11 @@ BlockRefTableWrite(BlockRefTableBuffer *buffer, void *data, size_t length)
 static void
 BlockRefTableFileTerminate(BlockRefTableBuffer *buffer)
 {
-	BlockRefTableSerializedEntry zentry = {0};
+	BlockRefTableSerializedEntry zentry;
 	pg_crc32c	crc;
 
 	/* Write a sentinel indicating that there are no more entries. */
+	memset(&zentry, 0, sizeof(zentry));
 	BlockRefTableWrite(buffer, &zentry,
 					   sizeof(BlockRefTableSerializedEntry));
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`blockreftable_iterate`
- 外部函数：`blockreftable_start_iterate`
- 外部函数：`error_callback`
- 外部函数：`io_callback`
- 外部函数：`memcpy`
- 外部函数：`palloc_array`
- 大写宏：`COMP_CRC32C`
- 大写宏：`CRC`
- 大写宏：`FRONTEND`
- 大写宏：`NULL`
- 外部类型：`BlockNumber`
- 外部类型：`BlockRefTable`
- 外部类型：`BlockRefTableBuffer`
- 外部类型：`BlockRefTableEntry`
- 外部类型：`BlockRefTableKey`
- 外部类型：`BlockRefTableReader`
- 外部类型：`BlockRefTableSerializedEntry`
- 外部类型：`Convert`
- 外部类型：`Extract`
- 外部类型：`ForkNumber`
- 外部类型：`If`
- 外部类型：`Loop`
- 外部类型：`MemoryContext`
- 外部类型：`Otherwise`
- 外部类型：`Read`
- 外部类型：`Refill`
- 外部类型：`RelFileLocator`
- 外部类型：`Sanity`
- 外部类型：`Update`
- 外部类型：`We`
- 外部类型：`Write`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-8edb73b4a8` → 本草稿移入 `cases/defect/auto-postgres-8edb73b4a8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
