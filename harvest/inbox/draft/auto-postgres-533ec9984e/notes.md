# auto-postgres-533ec9984e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#d1381d4e8319432f94af13c903751c98893a67f5](https://github.com/postgres/postgres/commit/d1381d4e8319432f94af13c903751c98893a67f5) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 18（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d1381d4e8319432f94af13c903751c98893a67f5 (https://github.com/postgres/postgres/commit/d1381d4e8319432f94af13c903751c98893a67f5)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 525；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d1381d4e8319432f94af13c903751c98893a67f5 heapam: Avoid pinning blocks twice during index scans. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -67,8 +67,12 @@ static pg_always_inline bool heapam_index_getnext_slot(IndexScanDesc scan,
 static pg_always_inline bool heapam_index_heap_fetch(IndexScanDesc scan,
 													 IndexScanHeapData *hscan,
 													 TupleTableSlot *slot,
+													 ScanDirection direction,
 													 bool amgetbatch,
 													 bool index_only);
+static inline bool heapam_index_scanpos_lastinblock(IndexScanDesc scan,
+													IndexScanHeapData *hscan,
+													ScanDirection direction);
 static pg_noinline bool heapam_index_only_heap_fetch(IndexScanDesc scan,
 													 bool amgetbatch);
 static pg_noinline void heapam_index_kill_item(IndexScanDesc scan,
@@ -137,6 +141,9 @@ heapam_index_scan_begin(IndexScanDesc scan, uint32 flags)
 	/* Remember if scan is read-only */
 	hscan->xs_readonly = (flags & SO_HINT_REL_READ_ONLY) != 0;
 
+	/* Pin transfer optimization state */
+	Assert(!hscan->xs_finalseen);
+
 	/* Resolve which xs_getnext_slot implementation to use for this scan */
 	if (scan->usebatchring)
 	{
@@ -212,7 +219,10 @@ heapam_index_scan_rescan(IndexScanDesc scan)
 	/*
 	 * Deliberately avoid dropping pins now held in xs_cbuf and xs_vmbuffer.
 	 * This saves cycles during certain tight nested loop joins (it can avoid
-	 * repeated pinning and unpinning of the same buffer across rescans).
+	 * repeated pinning and unpinning of the same buffer across rescans). This
+	 * only works because we also don't reset xs_finalseen.  If we did, the
+	 * scan would transfer its xs_cbuf pin to the slot along with the final
+	 * tuple of each rescan, and there would be no pin left to keep.
 	 */
 }
 
@@ -522,7 +532,8 @@ heapam_index_getnext_slot(IndexScanDesc scan, ScanDirection direction,
 		if (!index_only)
 		{
 			/* Plain index scan */
-			if (!heapam_index_heap_fetch(scan, hscan, slot, amgetbatch, false))
+			if (!heapam_index_heap_fetch(scan, hscan, slot, direction,
+										 amgetbatch, false))
 				continue;		/* no visible tuple, try next index entry */
 		}
 		else
@@ -570,17 +581,21 @@ heapam_index_getnext_slot(IndexScanDesc scan, ScanDirection direction,
  * because of HOT chains, although when using an MVCC snapshot it should be
  * impossible for more than one such tuple to exist.)
  *
- * Plain index scans have us store the tuple in their slot, and its buffer
- * stays pinned until a later call here (or heapam_index_scan_end) releases
- * it.  Index-only scans just need us to verify tuple visibility, so they pass
- * a NULL slot.
+ * Plain index scans have us store the tuple in their slot.  The scan keeps
+ * its own pin on the tuple's buffer (in xs_cbuf) until a later call here (or
+ * a call to heapam_index_scan_end) releases it.  The exception is a tuple
+ * that is the only one the scan is expected to fetch from its heap block:
+ * we transfer the pin to the slot along with it, and leave no pin in xs_cbuf.
+ * Index-only scans just need us to verify tuple visibility, so they pass a
+ * NULL slot.
  *
  * When the TID's whole HOT chain turns out to be dead, we arrange for the
  * index AM to kill its entry for the TID before returning false.
  */
 static pg_always_inline bool
 heapam_index_heap_fetch(IndexScanDesc scan, IndexScanHeapData *hscan,
-						TupleTableSlot *slot, bool amgetbatch, bool index_only)
+						TupleTableSlot *slot, ScanDirection direction,
+						bool amgetbatch, bool index_only)
 {
 	Relation	rel = scan->heapRelation;
 	ItemPointer tid = &scan->xs_heaptid;
@@ -619,6 +634,18 @@ heapam_index_heap_fetch(IndexScanDesc scan, IndexScanHeapData *hscan,
 		/* We're switching to a new heap block, so count it */
 		hscan->xs_blkswitch_count++;
 
+		/*
+		 * Drop the slot's pin on the old heap block (if any) before we pin
+		 * the new one, while the old buffer is likely still the one in
+		 * bufmgr's one-entry private refcount cache.  Leaving this to
+		 * ExecStoreBufferHeapTuple would be slower.  (The pin transfer logic
+		 * below also needs this.  It only runs with an empty slot, which
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`heapam_index_heap_fetch`
- 外部函数：`joins`
- 外部函数：`tableam_index_scanpos_killitem`
- 大写宏：`HOT`
- 大写宏：`MVCC`
- 大写宏：`NULL`
- 大写宏：`SO_HINT_REL_READ_ONLY`
- 大写宏：`TID`
- 外部类型：`Deliberately`
- 外部类型：`Index`
- 外部类型：`IndexScanDesc`
- 外部类型：`IndexScanHeapData`
- 外部类型：`ItemPointer`
- 外部类型：`MVCCScan`
- 外部类型：`Out`
- 外部类型：`Plain`
- 外部类型：`Relation`
- 外部类型：`Remember`
- 外部类型：`Resolve`
- 外部类型：`Tell`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`TupleTableSlot`
- 外部类型：`We`
- 外部类型：`When`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-533ec9984e` → 本草稿移入 `cases/defect/auto-postgres-533ec9984e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
