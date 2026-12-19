# auto-postgres-d34ffa278b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f4b9d6ebb18afa3841d364b06071c5ba7f615c04](https://github.com/postgres/postgres/commit/f4b9d6ebb18afa3841d364b06071c5ba7f615c04) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 40 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f4b9d6ebb18afa3841d364b06071c5ba7f615c04 (https://github.com/postgres/postgres/commit/f4b9d6ebb18afa3841d364b06071c5ba7f615c04)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 86；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f4b9d6ebb18afa3841d364b06071c5ba7f615c04 Add amgetbatch interface and adopt it in nbtree. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -23,6 +23,36 @@
 #include "storage/predicate.h"
 
 
+/*
+ * heapam's per-batch private opaque area (only used during index-only scans).
+ *
+ * Maintains a per-batch visibility information cache, populated on demand
+ * using the visibility map.  It is important that we set each batch item's
+ * batchvis[] entry exactly once (or not at all).
+ */
+typedef struct HeapBatchData
+{
+	/*
+	 * Range of batchvis[] entries with valid visibility info, in items[]-wise
+	 * terms.  An item's visibility is cached iff firstVisSet <= item <=
+	 * lastVisSet.
+	 */
+	int			firstVisSet;	/* first valid batchvis[] entry, or > last */
+	int			lastVisSet;		/* last valid batchvis[] entry, or < first */
+
+	/* maxitemsbatch-many all-visible states, valid only within range */
+	bool		batchvis[FLEXIBLE_ARRAY_MEMBER];
+} HeapBatchData;
+
+#define HEAP_BATCH_VIS_CACHED(hbatch, item) \
+	((item) >= (hbatch)->firstVisSet && (item) <= (hbatch)->lastVisSet)
+
+static bool heapam_index_plain_batch_getnext_slot(IndexScanDesc scan,
+												  ScanDirection direction,
+												  TupleTableSlot *slot);
+static bool heapam_index_only_batch_getnext_slot(IndexScanDesc scan,
+												 ScanDirection direction,
+												 TupleTableSlot *slot);
 static bool heapam_index_plain_tuple_getnext_slot(IndexScanDesc scan,
 												  ScanDirection direction,
 												  TupleTableSlot *slot);
@@ -32,14 +62,35 @@ static bool heapam_index_only_tuple_getnext_slot(IndexScanDesc scan,
 static pg_always_inline bool heapam_index_getnext_slot(IndexScanDesc scan,
 													   ScanDirection direction,
 													   TupleTableSlot *slot,
+													   bool amgetbatch,
 													   bool index_only);
 static pg_always_inline bool heapam_index_heap_fetch(IndexScanDesc scan,
 													 IndexScanHeapData *hscan,
 													 TupleTableSlot *slot,
+													 bool amgetbatch,
 													 bool index_only);
-static pg_noinline bool heapam_index_only_heap_fetch(IndexScanDesc scan);
-static pg_noinline void heapam_index_kill_item(IndexScanDesc scan);
+static pg_noinline bool heapam_index_only_heap_fetch(IndexScanDesc scan,
+													 bool amgetbatch);
+static pg_noinline void heapam_index_kill_item(IndexScanDesc scan,
+											   bool amgetbatch);
 static inline bool heapam_index_visited_pages_exceeded(IndexScanDesc scan);
+static inline bool heapam_index_vm_all_visible(IndexScanDesc scan,
+											   IndexScanHeapData *hscan,
+											   BlockNumber heapblkno);
+static pg_always_inline bool heapam_index_batch_getnext_tid(IndexScanDesc scan,
+															ScanDirection direction,
+															bool *all_visible);
+static inline void heapam_index_set_scanpos_tid(IndexScanDesc scan,
+												IndexScanHeapData *hscan,
+												ScanDirection direction,
+												IndexScanBatch scanBatch,
+												BatchRingItemPos *scanPos,
+												bool *all_visible);
+static pg_noinline void heapam_index_batch_pos_visibility(IndexScanDesc scan,
+														  ScanDirection direction,
+														  IndexScanBatch batch,
+														  HeapBatchData *hbatch,
+														  BatchRingItemPos *pos);
 
 /*
  * TID-based lookup used by constraint enforcement code (e.g., unique index
@@ -75,31 +126,89 @@ heapam_index_scan_begin(IndexScanDesc scan, uint32 flags)
 {
 	IndexScanHeapData *hscan = palloc0_object(IndexScanHeapData);
 
-	hscan->xs_cbuf = InvalidBuffer;
+	/* Current heap block state */
+	Assert(hscan->xs_cbuf == InvalidBuffer);
 	hscan->xs_blk = InvalidBlockNumber;
-	hscan->xs_vmbuffer = InvalidBuffer;
+
+	/* VM related state */
+	Assert(hscan->xs_vmbuffer == InvalidBuffer);
+	hscan->xs_vm_items = 1;
 
 	/* Remember if scan is read-only */
 	hscan->xs_readonly = (flags & SO_HINT_REL_READ_ONLY) != 0;
 
 	/* Resolve which xs_getnext_slot implementation to use for this scan */
-	if (scan->xs_want_itup)
-		scan->xs_getnext_slot = heapam_index_only_tuple_getnext_slot;
+	if (scan->usebatchring)
+	{
+		/* amgetbatch index AM *
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`code`
- 外部函数：`heapam_index_kill_item`
- 外部函数：`heapam_index_visited_pages_exceeded`
- 外部函数：`joins`
- 外部函数：`likely`
- 外部函数：`palloc0_object`
- 外部函数：`pfree`
- 外部函数：`tableam_index_getnext_tid`
- 外部函数：`unlikely`
- 大写宏：`HOT`
- 大写宏：`MVCC`
- 大写宏：`NULL`
- 大写宏：`SO_HINT_REL_READ_ONLY`
- 大写宏：`TID`
- 大写宏：`VM_ALL_VISIBLE`
- 外部类型：`Common`
- 外部类型：`Deliberately`
- 外部类型：`Expose`
- 外部类型：`Fill`
- 外部类型：`For`
- 外部类型：`Heap`
- 外部类型：`Index`
- 外部类型：`IndexScanDesc`
- 外部类型：`IndexScanHeapData`
- 外部类型：`InvalidBlockNumber`
- 外部类型：`InvalidBuffer`
- 外部类型：`ItemPointer`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Only`
- 外部类型：`Page`
- 外部类型：`Plain`
- 外部类型：`RecentXmin`
- 外部类型：`Relation`
- 外部类型：`Remember`
- 外部类型：`Resolve`
- 外部类型：`ScanDirection`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`TupleTableSlot`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-d34ffa278b` → 本草稿移入 `cases/defect/auto-postgres-d34ffa278b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
