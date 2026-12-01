# auto-postgres-dcddbebb4d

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
| 外部依赖数（dep_count） | 48 |
| 编译错误数（gcc syntax-only） | 15（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b7822f9992216f9aa85422337c15f1e7a8d6db72 (https://github.com/postgres/postgres/commit/b7822f9992216f9aa85422337c15f1e7a8d6db72)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 3312；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b7822f9992216f9aa85422337c15f1e7a8d6db72 Make tuplestores support absolute row numbers, fixing a WindowAgg bug. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -70,8 +70,7 @@ typedef struct WindowObjectData
 	void	   *localmem;		/* WinGetPartitionLocalMemory's chunk */
 	int			markptr;		/* tuplestore mark pointer for this fn */
 	int			readptr;		/* tuplestore read pointer for this fn */
-	int64		markpos;		/* row that markptr is positioned on */
-	int64		seekpos;		/* row that readptr is positioned on */
+	int64		markpos;		/* oldest row this fn may still fetch */
 	uint8	  **notnull_info;	/* not null info for each func args */
 	int64	   *num_notnull_info;	/* track size (number of tuples in
 									 * partition) of the notnull_info array
@@ -1294,26 +1293,31 @@ begin_partition(WindowAggState *winstate)
 		}
 	}
 
-	/* Create new tuplestore if not done already. */
+	/*
+	 * Create new tuplestore if not done already.  If we do have one, check
+	 * that it was cleared by release_partition; this is important since we
+	 * depend on absolute row numbering within the tuplestore.
+	 */
 	if (unlikely(winstate->buffer == NULL))
 		prepare_tuplestore(winstate);
+	else
+		Assert(tuplestore_tuple_count(winstate->buffer) == 0);
 
 	winstate->next_partition = false;
 
 	if (winstate->numaggs > 0)
 	{
 		WindowObject agg_winobj = winstate->agg_winobj;
 
-		/* reset mark and see positions for aggregate functions */
-		agg_winobj->markpos = -1;
-		agg_winobj->seekpos = -1;
+		/* Reset mark position for aggregate functions */
+		agg_winobj->markpos = 0;
 
 		/* Also reset the row counters for aggregates */
 		winstate->aggregatedbase = 0;
 		winstate->aggregatedupto = 0;
 	}
 
-	/* reset mark and seek positions for each real window function */
+	/* Reset mark position for each real window function */
 	for (int i = 0; i < numfuncs; i++)
 	{
 		WindowStatePerFunc perfuncstate = &(winstate->perfunc[i]);
@@ -1322,8 +1326,7 @@ begin_partition(WindowAggState *winstate)
 		{
 			WindowObject winobj = perfuncstate->winobj;
 
-			winobj->markpos = -1;
-			winobj->seekpos = -1;
+			winobj->markpos = 0;
 
 			/* reset null map */
 			if (winobj->ignore_nulls == IGNORE_NULLS ||
@@ -3307,59 +3310,19 @@ window_gettupleslot(WindowObject winobj, int64 pos, TupleTableSlot *slot)
 	tuplestore_select_read_pointer(winstate->buffer, winobj->readptr);
 
 	/*
-	 * Advance or rewind until we are within one tuple of the one we want.
+	 * Position the read pointer on the wanted row by its absolute number; the
+	 * partition's rows are numbered from 0 in the tuplestore.
 	 */
-	if (winobj->seekpos < pos - 1)
-	{
-		if (!tuplestore_skiptuples(winstate->buffer,
-								   pos - 1 - winobj->seekpos,
-								   true))
-			elog(ERROR, "unexpected end of tuplestore");
-		winobj->seekpos = pos - 1;
-	}
-	else if (winobj->seekpos > pos + 1)
-	{
-		if (!tuplestore_skiptuples(winstate->buffer,
-								   winobj->seekpos - (pos + 1),
-								   false))
-			elog(ERROR, "unexpected end of tuplestore");
-		winobj->seekpos = pos + 1;
-	}
-	else if (winobj->seekpos == pos)
-	{
-		/*
-		 * There's no API to refetch the tuple at the current position.  We
-		 * have to move one tuple forward, and then one backward.  (We don't
-		 * do it the other way because we might try to fetch the row before
-		 * our mark, which isn't allowed.)  XXX this case could stand to be
-		 * optimized.
-		 */
-		tuplestore_advance(winstate->buffer, true);
-		winobj->seekpos++;
-	}
+	if (!tuplestore_seek(winstate->buffer, pos))
+		elog(ERROR, "unexpected end of tuplestore");
 
 	/*
-	 * Now we should be on the tuple immediately before or after the one we
-	 * want, so just fetch forwards or backwards as appropriate.
-	 *
 	 * Notice that we tell tuplestore_gettupleslot to make a physical copy of
 	 * the fetched tuple.  This ensures that the slot's contents remain valid
 	 * through manipulations of the tuplestore, which some callers depend on.
 	 */
-	if (winobj->seekpos > pos)
-	{
-		if (!tuplestore_gettupleslot(winstate->buffer, false, true, slot))
-			elog(ERROR, "unexpected end of tuplestore");
-		winobj->seekpos--;
-	}
-	else
-	{
-		if (!tuplestore_gett
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`elog`
- 外部函数：`group`
- 外部函数：`prepare_tuplestore`
- 外部函数：`tuplestore_alloc_read_pointer`
- 外部函数：`tuplestore_begin_heap`
- 外部函数：`tuplestore_select_read_pointer`
- 外部函数：`tuplestore_set_eflags`
- 外部函数：`tuplestore_skiptuples`
- 外部函数：`unlikely`
- 大写宏：`API`
- 大写宏：`BACKWARD`
- 大写宏：`ERROR`
- 大写宏：`EXCLUSION`
- 大写宏：`EXEC_FLAG_BACKWARD`
- 大写宏：`FRAMEOPTION_END_CURRENT_ROW`
- 大写宏：`FRAMEOPTION_END_OFFSET`
- 大写宏：`FRAMEOPTION_EXCLUDE_GROUP`
- 大写宏：`FRAMEOPTION_EXCLUDE_TIES`
- 大写宏：`FRAMEOPTION_EXCLUSION`
- 大写宏：`FRAMEOPTION_GROUPS`
- 大写宏：`FRAMEOPTION_RANGE`
- 大写宏：`FRAMEOPTION_START_CURRENT_ROW`
- 大写宏：`FRAMEOPTION_START_OFFSET`
- 大写宏：`FRAMEOPTION_START_UNBOUNDED_PRECEDING`
- 大写宏：`GROUPS`
- 大写宏：`IGNORE_NULLS`
- 大写宏：`NULL`
- 大写宏：`RANGE`
- 大写宏：`REWIND`
- 外部类型：`Advance`
- 外部类型：`Also`
- 外部类型：`Create`
- 外部类型：`If`
- 外部类型：`Must`
- 外部类型：`Set`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`We`
- 外部类型：`WinGetPartitionLocalMemory`
- 外部类型：`WindowAgg`
- 外部类型：`WindowAggState`
- 外部类型：`WindowObject`
- 外部类型：`WindowStatePerFunc`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-dcddbebb4d` → 本草稿移入 `cases/defect/auto-postgres-dcddbebb4d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
