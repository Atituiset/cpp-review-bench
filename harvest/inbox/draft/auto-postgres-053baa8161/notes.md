# auto-postgres-053baa8161

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#0052a0b245d5c15a5d68dbd112ef860718ae78f9](https://github.com/postgres/postgres/commit/0052a0b245d5c15a5d68dbd112ef860718ae78f9) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 33 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0052a0b245d5c15a5d68dbd112ef860718ae78f9 (https://github.com/postgres/postgres/commit/0052a0b245d5c15a5d68dbd112ef860718ae78f9)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 336；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0052a0b245d5c15a5d68dbd112ef860718ae78f9 Adopt amgetbatch interface in hash index AM. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -114,10 +114,10 @@ hashhandler(PG_FUNCTION_ARGS)
 		.amadjustmembers = hashadjustmembers,
 		.ambeginscan = hashbeginscan,
 		.amrescan = hashrescan,
-		.amgetbatch = NULL,
-		.amunguardbatch = NULL,
-		.amkillitemsbatch = NULL,
-		.amgettuple = hashgettuple,
+		.amgetbatch = hashgetbatch,
+		.amunguardbatch = hashunguardbatch,
+		.amkillitemsbatch = hashkillitemsbatch,
+		.amgettuple = NULL,
 		.amgetbitmap = hashgetbitmap,
 		.amendscan = hashendscan,
 		.amposreset = NULL,
@@ -300,53 +300,39 @@ hashinsert(Relation rel, Datum *values, bool *isnull,
 
 
 /*
- *	hashgettuple() -- Get the next tuple in the scan.
+ *	hashgetbatch() -- Get the first or next batch of tuples in the scan
  */
-bool
-hashgettuple(IndexScanDesc scan, ScanDirection dir)
+IndexScanBatch
+hashgetbatch(IndexScanDesc scan, IndexScanBatch priorbatch, ScanDirection dir)
 {
 	HashScanOpaque so = (HashScanOpaque) scan->opaque;
-	bool		res;
+	IndexScanBatch batch;
 
 	/* Hash indexes are always lossy since we store only the hash code */
-	scan->xs_recheck = true;
+	Assert(scan->xs_recheck);
+
+	if (priorbatch == NULL)
+		batch = _hash_first(scan, dir);
+	else
+		batch = _hash_next(scan, dir, priorbatch);
 
 	/*
-	 * If we've already initialized this scan, we can just advance it in the
-	 * appropriate direction.  If we haven't done so yet, we call a routine to
-	 * get the first item in the scan.
+	 * When the just-read page already ended the scan in either/both scan
+	 * directions, mark its batch accordingly
 	 */
-	if (!HashScanPosIsValid(so->currPos))
-		res = _hash_first(scan, dir);
-	else
+	if (batch)
 	{
-		/*
-		 * Check to see if we should kill the previously-fetched tuple.
-		 */
-		if (scan->kill_prior_tuple)
-		{
-			/*
-			 * Yes, so remember it for later. (We'll deal with all such tuples
-			 * at once right after leaving the index page or at end of scan.)
-			 * In case if caller reverses the indexscan direction it is quite
-			 * possible that the same item might get entered multiple times.
-			 * But, we don't detect that; instead, we just forget any excess
-			 * entries.
-			 */
-			if (so->killedItems == NULL)
-				so->killedItems = palloc_array(int, MaxIndexTuplesPerPage);
-
-			if (so->numKilled < MaxIndexTuplesPerPage)
-				so->killedItems[so->numKilled++] = so->currPos.itemIndex;
-		}
-
-		/*
-		 * Now continue the scan.
-		 */
-		res = _hash_next(scan, dir);
+		HashBatchData *hashbatch = HashBatchGetData(scan, batch);
+
+		if (!BlockNumberIsValid(hashbatch->nextPage) &&
+			(!so->hashso_scans_buc_pair || !hashbatch->inPopulatedBuc))
+			batch->knownEndForward = true;
+		if (!BlockNumberIsValid(hashbatch->prevPage) &&
+			(!so->hashso_scans_buc_pair || hashbatch->inPopulatedBuc))
+			batch->knownEndBackward = true;
 	}
 
-	return res;
+	return batch;
 }
 
 
@@ -356,28 +342,31 @@ hashgettuple(IndexScanDesc scan, ScanDirection dir)
 int64
 hashgetbitmap(IndexScanDesc scan, TIDBitmap *tbm)
 {
-	HashScanOpaque so = (HashScanOpaque) scan->opaque;
-	bool		res;
+	IndexScanBatch batch;
 	int64		ntids = 0;
-	HashScanPosItem *currItem;
 
-	res = _hash_first(scan, ForwardScanDirection);
+	/* Fetch the first batch */
+	batch = _hash_first(scan, ForwardScanDirection);
 
-	while (res)
+	while (batch != NULL)
 	{
-		currItem = &so->currPos.items[so->currPos.itemIndex];
+		for (int itemIndex = batch->firstItem;
+			 itemIndex <= batch->lastItem;
+			 itemIndex++)
+		{
+			tbm_add_tuples(tbm, &batch->items[itemIndex].tableTid, 1, true);
+			ntids++;
+		}
 
 		/*
-		 * _hash_first and _hash_next handle eliminate dead index entries
-		 * whenever scan->ignore_killed_tuples is true.  Therefore, there's
-		 * nothing to do here except add the results to the TIDBitmap.
+		 * _hash_next releases the prior batch for bitmap callers before
+		 * allocating the next one, so only one batch is ever used at a time
 		 */
-		tbm_add_tuples(tbm, &(currItem->heapTid), 1, true);
-		ntids++;
-
-		res = _hash_next(scan, ForwardScanDirection);
+		batch = _hash_next(scan,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_hash_dropscanbuf`
- 外部函数：`_hash_first`
- 外部函数：`_hash_kill_items`
- 外部函数：`_hash_next`
- 外部函数：`invalid`
- 外部函数：`memcpy`
- 外部函数：`palloc_array`
- 外部函数：`palloc_object`
- 外部函数：`pfree`
- 外部函数：`tbm_add_tuples`
- 大写宏：`NULL`
- 外部类型：`Before`
- 外部类型：`But`
- 外部类型：`Check`
- 外部类型：`ForwardScanDirection`
- 外部类型：`Get`
- 外部类型：`Hash`
- 外部类型：`HashScanOpaque`
- 外部类型：`HashScanOpaqueData`
- 外部类型：`HashScanPosItem`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`IndexScanDesc`
- 外部类型：`InvalidBuffer`
- 外部类型：`MaxIndexTuplesPerPage`
- 外部类型：`Now`
- 外部类型：`Relation`
- 外部类型：`ScanDirection`
- 外部类型：`ScanKey`
- 外部类型：`ScanKeyData`
- 外部类型：`TIDBitmap`
- 外部类型：`Therefore`
- 外部类型：`Update`
- 外部类型：`We`
- 外部类型：`Yes`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-053baa8161` → 本草稿移入 `cases/defect/auto-postgres-053baa8161/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
