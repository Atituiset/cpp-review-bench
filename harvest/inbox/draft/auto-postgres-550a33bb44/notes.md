# auto-postgres-550a33bb44

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b7822f9992216f9aa85422337c15f1e7a8d6db72](https://github.com/postgres/postgres/commit/b7822f9992216f9aa85422337c15f1e7a8d6db72) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 111 |
| 编译错误数（gcc syntax-only） | 39（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b7822f9992216f9aa85422337c15f1e7a8d6db72 (https://github.com/postgres/postgres/commit/b7822f9992216f9aa85422337c15f1e7a8d6db72)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 1271；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b7822f9992216f9aa85422337c15f1e7a8d6db72 Make tuplestores support absolute row numbers, fixing a WindowAgg bug. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4,7 +4,7 @@
  *	  Generalized routines for temporary tuple storage.
  *
  * This module handles temporary storage of tuples for purposes such
- * as Materialize nodes, hashjoin batch files, etc.  It is essentially
+ * as Materialize nodes, CTE scans, etc.  It is essentially
  * a dumbed-down version of tuplesort.c; it does no sorting of tuples
  * but can only store and regurgitate a sequence of tuples.  However,
  * because no sort is required, it is allowed to start reading the sequence
@@ -39,8 +39,9 @@
  * current write position, and the write-position variables in the tuplestore
  * aren't kept up to date.  Similarly, in TSS_READFILE state the temp file's
  * seek position is the active read pointer's position, and that read pointer
- * isn't kept up to date.  We update the appropriate variables using ftell()
- * before switching to the other state or activating a different read pointer.
+ * isn't kept up to date.  We update the appropriate variables using
+ * BufFileTell() before switching to the other state or activating a different
+ * read pointer.
  *
  *
  * Portions Copyright (c) 1996-2026, PostgreSQL Global Development Group
@@ -78,22 +79,41 @@ typedef enum
 } TupStoreStatus;
 
 /*
- * State for a single read pointer.  If we are in state INMEM then all the
- * read pointers' "current" fields denote the read positions.  In state
- * WRITEFILE, the file/offset fields denote the read positions.  In state
- * READFILE, inactive read pointers have valid file/offset, but the active
- * read pointer implicitly has position equal to the temp file's seek position.
+ * State for a single read pointer.
  *
- * Special case: if eof_reached is true, then the pointer's read position is
- * implicitly equal to the write position, and current/file/offset aren't
- * maintained.  This way we need not update all the read pointers each time
- * we write.
+ * eflags shows the capability flags required for this pointer (which can
+ * be different from one pointer to another).
+ *
+ * eof_reached is set true when the pointer is moved to EOF, as by a forward
+ * read that fails to fetch another tuple.  While it is true, the pointer's
+ * read position is implicitly equal to the write position, and we do not
+ * maintain row/current/file/offset.  This rule saves us from having to
+ * update such read pointers each time we write.
+ *
+ * row is the absolute row number of the next record to be read by this
+ * pointer, counting from 0 as the first record inserted after tuplestore
+ * creation or tuplestore_clear().  (Note that tuplestore_trim() does not
+ * renumber rows, though it does make earlier rows inaccessible.)
+ *
+ * current is valid only in state INMEM: it is the pointer's current read
+ * position as an index into the in-memory array.
+ *
+ * file/offset are valid in the non-INMEM states: they denote the pointer's
+ * current read position in the underlying BufFile.  In state WRITEFILE,
+ * all pointers' file/offset fields are valid.  In state READFILE, inactive
+ * read pointers have valid file/offset, but the active read pointer
+ * implicitly has position equal to the temp file's seek position, and we
+ * do not update its file/offset fields.
  */
 typedef struct
 {
 	int			eflags;			/* capability flags */
 	bool		eof_reached;	/* read has reached EOF */
+	/* remaining fields are only valid when !eof_reached */
+	int64		row;			/* next absolute row number to read */
+	/* fields only valid in INMEM state: */
 	int			current;		/* next array index to read */
+	/* fields only valid in WRITEFILE/READFILE state: */
 	int			file;			/* temp file# */
 	pgoff_t		offset;			/* byte offset in file */
 } TSReadPointer;
@@ -107,7 +127,6 @@ struct Tuplestorestate
 	int			eflags;			/* capability flags (OR of pointers' flags) */
 	bool		backward;		/* store extra length words in file? */
 	bool		interXact;		/* keep open through transactions? */
-	bool		truncated;		/* tuplestore_trim has removed tuples? */
 	bool		usedDisk;		/* used by tuplest
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`direction`
- 外部函数：`elog`
- 外部函数：`ereport`
- 外部函数：`errcode_for_file_access`
- 外部函数：`errmsg`
- 外部函数：`fails`
- 外部函数：`file`
- 外部函数：`flags`
- 外部函数：`ftell`
- 外部函数：`memmove`
- 外部函数：`minimal_tuple_from_heap_tuple`
- 外部函数：`palloc_array`
- 外部函数：`pfree`
- 外部函数：`repalloc_huge`
- 外部函数：`truncated`
- 外部函数：`tuplestore_get_stats`
- 外部函数：`tuplestore_gettuple`
- 外部函数：`tuplestore_trim`
- 大写宏：`API`
- 大写宏：`BACKWARD`
- 大写宏：`CHECK_FOR_INTERRUPTS`
- 大写宏：`EOF`
- 大写宏：`ERROR`
- 大写宏：`EXEC_FLAG_BACKWARD`
- 大写宏：`EXEC_FLAG_REWIND`
- 大写宏：`INMEM`
- 大写宏：`INT_MAX`
- 大写宏：`MAX_KILOBYTES`
- 大写宏：`NULL`
- 大写宏：`READFILE`
- 大写宏：`REWIND`
- 大写宏：`SEEK_CUR`
- 大写宏：`SEEK_SET`
- 大写宏：`TSS_INMEM`
- 大写宏：`TSS_READFILE`
- 大写宏：`TSS_WRITEFILE`
- 大写宏：`USE_ASSERT_CHECKING`
- 大写宏：`WRITEFILE`
- 大写宏：`XXX`
- 外部类型：`Abandon`
- 外部类型：`Advance`
- 外部类型：`Any`
- 外部类型：`As`
- 外部类型：`Assert`
- 外部类型：`Back`
- 外部类型：`Backward`
- 外部类型：`Below`
- 外部类型：`BufFile`
- 外部类型：`BufFileTell`
- 外部类型：`But`
- 外部类型：`Calling`
- 外部类型：`Check`
- 外部类型：`Clamp`
- 外部类型：`CurrentResourceOwner`
- 外部类型：`Delete`
- 外部类型：`Development`
- 外部类型：`Done`
- 外部类型：`Find`
- 外部类型：`Forget`
- 外部类型：`Freeze`
- 外部类型：`Generalized`
- 外部类型：`Global`
- 外部类型：`Group`
- 外部类型：`Grow`
- 外部类型：`HeapTuple`
- 外部类型：`Here`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Increase`
- 外部类型：`It`
- 外部类型：`Make`
- 外部类型：`Materialize`
- 外部类型：`MaxAllocHugeSize`
- 外部类型：`MemoryContext`
- 外部类型：`MinimalTuple`
- 外部类型：`Must`
- 外部类型：`No`
- 外部类型：`Nope`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`On`
- 外部类型：`Portal`
- 外部类型：`Portions`
- 外部类型：`Possible`
- 外部类型：`PostgreSQL`
- 外部类型：`Reading`
- 外部类型：`Release`
- 外部类型：`ResourceOwner`
- 外部类型：`Returns`
- 外部类型：`Select`
- 外部类型：`Similarly`
- 外部类型：`Size`
- 外部类型：`Skip`
- 外部类型：`Slide`
- 外部类型：`So`
- 外部类型：`Special`
- 外部类型：`Stash`
- 外部类型：`State`
- 外部类型：`Strictly`
- 外部类型：`Switch`
- 外部类型：`TSReadPointer`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`These`
- 外部类型：`Think`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Tuples`
- 外部类型：`Tuplestorestate`
- 外部类型：`Update`
- 外部类型：`We`
- 外部类型：`Writing`
- 外部类型：`Zero`
- 外部类型：`pgoff_t`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-550a33bb44` → 本草稿移入 `cases/defect/auto-postgres-550a33bb44/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
