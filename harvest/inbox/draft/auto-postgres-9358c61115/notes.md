# auto-postgres-9358c61115

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f6c9e03c60866f5442a7ca6f67d3d02323c06a2f](https://github.com/postgres/postgres/commit/f6c9e03c60866f5442a7ca6f67d3d02323c06a2f) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 316 |
| 编译错误数（gcc syntax-only） | 44（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f6c9e03c60866f5442a7ca6f67d3d02323c06a2f (https://github.com/postgres/postgres/commit/f6c9e03c60866f5442a7ca6f67d3d02323c06a2f)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 772；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f6c9e03c60866f5442a7ca6f67d3d02323c06a2f Add sampling statistics to autoanalyze completion logs :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -88,11 +88,13 @@ static VacAttrStats *examine_attribute(Relation onerel, int attnum,
 									   Node *index_expr);
 static int	acquire_sample_rows(Relation onerel, int elevel,
 								HeapTuple *rows, int targrows,
-								double *totalrows, double *totaldeadrows);
+								double *totalrows, double *totaldeadrows,
+								StringInfo sampling_info);
 static int	compare_rows(const void *a, const void *b, void *arg);
 static int	acquire_inherited_sample_rows(Relation onerel, int elevel,
 										  HeapTuple *rows, int targrows,
-										  double *totalrows, double *totaldeadrows);
+										  double *totalrows, double *totaldeadrows,
+										  StringInfo sampling_info);
 static void update_attstats(Oid relid, bool inh,
 							int natts, VacAttrStats **vacattrstats);
 static Datum std_fetch_func(VacAttrStatsP stats, int rownum, bool *isNull);
@@ -213,9 +215,7 @@ analyze_rel(Oid relid, RangeVar *relation,
 	if (onerel->rd_rel->relkind == RELKIND_RELATION ||
 		onerel->rd_rel->relkind == RELKIND_MATVIEW)
 	{
-		/* Regular table, so we'll use the regular row acquisition function */
-		acquirefunc = acquire_sample_rows;
-		/* Also get regular table's size */
+		/* Get regular table's size */
 		relpages = RelationGetNumberOfBlocks(onerel);
 	}
 	else if (onerel->rd_rel->relkind == RELKIND_FOREIGN_TABLE)
@@ -321,9 +321,9 @@ analyze_rel(Oid relid, RangeVar *relation,
 /*
  *	do_analyze_rel() -- analyze one relation, recursively or not
  *
- * Note that "acquirefunc" is only relevant for the non-inherited case.
- * For the inherited case, acquire_inherited_sample_rows() determines the
- * appropriate acquirefunc for each child table.
+ * "acquirefunc" is used only for non-inherited analysis of foreign tables.
+ * For inherited analysis, acquire_inherited_sample_rows() determines how
+ * to sample each child table.
  */
 static void
 do_analyze_rel(Relation onerel, const VacuumParams *params,
@@ -351,6 +351,7 @@ do_analyze_rel(Relation onerel, const VacuumParams *params,
 	PGRUsage	ru0;
 	TimestampTz starttime = 0;
 	MemoryContext caller_context;
+	StringInfo	sampling_info = NULL;
 	Oid			save_userid;
 	int			save_sec_context;
 	int			save_nestlevel;
@@ -383,6 +384,16 @@ do_analyze_rel(Relation onerel, const VacuumParams *params,
 										ALLOCSET_DEFAULT_SIZES);
 	caller_context = MemoryContextSwitchTo(anl_context);
 
+	/*
+	 * Buffer automatic sampling details if completion logging is enabled or
+	 * DEBUG2 output is currently requested.  The duration threshold is
+	 * checked at completion.  Manual ANALYZE reports sampling details
+	 * immediately.
+	 */
+	if (AmAutoVacuumWorkerProcess() &&
+		(instrument || message_level_is_interesting(DEBUG2)))
+		sampling_info = makeStringInfo();
+
 	/*
 	 * Switch to the table owner's userid, so that any index functions are run
 	 * as that user.  Also lock down security-restricted operations and
@@ -562,7 +573,10 @@ do_analyze_rel(Relation onerel, const VacuumParams *params,
 	if (inh)
 		numrows = acquire_inherited_sample_rows(onerel, elevel,
 												rows, targrows,
-												&totalrows, &totaldeadrows);
+												&totalrows, &totaldeadrows, sampling_info);
+	else if (onerel->rd_rel->relkind != RELKIND_FOREIGN_TABLE)
+		numrows = acquire_sample_rows(onerel, elevel, rows, targrows,
+									  &totalrows, &totaldeadrows, sampling_info);
 	else
 		numrows = (*acquirefunc) (onerel, elevel,
 								  rows, targrows,
@@ -765,13 +779,14 @@ do_analyze_rel(Relation onerel, const VacuumParams *params,
 	vac_close_indexes(nindexes, Irel, NoLock);
 
 	/* Log the action if appropriate */
-	if (instrument)
+	if (instrument || sampling_info != NULL)
 	{
 		TimestampTz endtime = GetCurrentTimestamp();
 
-		if (verbose || params->log_analyze_min_duration == 0 ||
-			TimestampDifferenceExceeds(starttime, endtime,
-									   params->log_analyze_min_duration))
+		if (instrument &&
+			(verbose || params->log_analyze_min_duration == 0 ||
+			 TimestampDifferenceExceeds(starttime, en
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_`
- 外部函数：`add`
- 外部函数：`appendStringInfo`
- 外部函数：`assume`
- 外部函数：`attnameAttNum`
- 外部函数：`build_statistic_tuple`
- 外部函数：`called`
- 外部函数：`ceil`
- 外部函数：`compute_stats`
- 外部函数：`construct_array`
- 外部函数：`construct_array_builtin`
- 外部函数：`count`
- 外部函数：`datumCopy`
- 外部函数：`do_analyze_rel`
- 外部函数：`duplicates`
- 外部函数：`elog`
- 外部函数：`eqsel`
- 外部函数：`ereport`
- 外部函数：`errmsg`
- 外部函数：`errmsg_internal`
- 外部函数：`exprCollation`
- 外部函数：`exprType`
- 外部函数：`exprTypmod`
- 外部函数：`fetchfunc`
- 外部函数：`floor`
- 外部函数：`fmgr_info`
- 外部函数：`get_attribute_options`
- 外部函数：`get_database_name`
- 外部函数：`get_namespace_name`
- 外部函数：`get_opcode`
- 外部函数：`get_sort_group_operators`
- 外部函数：`ginvacuumcleanup`
- 外部函数：`heap_form_tuple`
- 外部函数：`heap_freetuple`
- 外部函数：`heap_getattr`
- 外部函数：`heap_modify_tuple`
- 外部函数：`index_vacuum_cleanup`
- 外部函数：`initStringInfo`
- 外部函数：`last`
- 外部函数：`lfirst`
- 外部函数：`list_free`
- 外部函数：`list_head`
- 外部函数：`list_length`
- 外部函数：`ln`
- 外部函数：`lnext`
- 外部函数：`memmove`
- 外部函数：`memset`
- 外部函数：`nulls`
- 外部函数：`palloc0_array`
- 外部函数：`palloc0_object`
- 外部函数：`palloc_array`
- 外部函数：`palloc_object`
- 外部函数：`pfree`
- 外部函数：`pg_rusage_init`
- 外部函数：`pg_rusage_show`
- 外部函数：`pgstat_progress_update_param`
- 外部函数：`pgstat_report_analyze`
- 外部函数：`qsort_interruptible`
- 外部函数：`rows`
- 外部函数：`sqrt`
- 外部函数：`statistics`
- 外部函数：`strVal`
- 外部函数：`strlen`
- 外部函数：`sum`
- 外部函数：`swapDatum`
- 外部函数：`swapInt`
- 外部函数：`table_close`
- 外部函数：`table_open`
- 外部函数：`toast_raw_datum_size`
- 外部函数：`vac_close_indexes`
- 外部函数：`vac_open_indexes`
- 外部函数：`vac_update_relstats`
- 外部函数：`vacuum_delay_point`
- 外部函数：`visibilitymap_count`
- 大写宏：`ACM`
- 大写宏：`ALLOCSET_DEFAULT_SIZES`
- 大写宏：`ANALYZE`
- 大写宏：`API`
- 大写宏：`ATTNUM`
- 大写宏：`ATTRIBUTE_GENERATED_VIRTUAL`
- 大写宏：`BLCKSZ`
- 大写宏：`CCI`
- 大写宏：`ERROR`
- 大写宏：`FLOAT4OID`
- 大写宏：`GETSTRUCT`
- 大写宏：`GIN`
- 大写宏：`GUC`
- 大写宏：`IBM`
- 大写宏：`INCLUDE`
- 大写宏：`INDEX_CLEANUP`
- 大写宏：`INDEX_MAX_KEYS`
- 大写宏：`INFO`
- 大写宏：`LOG`
- 大写宏：`MCV`
- 大写宏：`NIL`
- 大写宏：`NULL`
- 大写宏：`OFF`
- 大写宏：`PG_DETOAST_DATUM`
- 大写宏：`PROGRESS_ANALYZE_DELAY_TIME`
- 大写宏：`PROGRESS_ANALYZE_PHASE`
- 大写宏：`PROGRESS_ANALYZE_PHASE_ACQUIRE_SAMPLE_ROWS`
- 大写宏：`PROGRESS_ANALYZE_PHASE_ACQUIRE_SAMPLE_ROWS_INH`
- 大写宏：`PROGRESS_ANALYZE_PHASE_COMPUTE_STATS`
- 大写宏：`PROGRESS_ANALYZE_PHASE_FINALIZE_ANALYZE`
- 大写宏：`RELKIND_FOREIGN_TABLE`
- 大写宏：`RELKIND_HAS_STORAGE`
- 大写宏：`RELKIND_MATVIEW`
- 大写宏：`RELKIND_PARTITIONED_TABLE`
- 大写宏：`RELKIND_RELATION`
- 大写宏：`SECURITY_RESTRICTED_OPERATION`
- 大写宏：`SIGMOD`
- 大写宏：`STATISTIC_KIND_CORRELATION`
- 大写宏：`STATISTIC_KIND_HISTOGRAM`
- 大写宏：`STATISTIC_KIND_MCV`
- 大写宏：`STATISTIC_NUM_SLOTS`
- 大写宏：`STATRELATTINH`
- 大写宏：`TYPEOID`
- 大写宏：`VACOPT_VACUUM`
- 大写宏：`VACOPT_VERBOSE`
- 大写宏：`VACUUM`
- 大写宏：`VARSIZE_ANY`
- 大写宏：`WAL`
- 大写宏：`XXX`
- 外部类型：`AMs`
- 外部类型：`Accept`
- 外部类型：`AccessShareLock`
- 外部类型：`Acquire`
- 外部类型：`AcquireSampleRowsFunc`
- 外部类型：`Add`
- 外部类型：`All`
- 外部类型：`Also`
- 外部类型：`Although`
- 外部类型：`Analyze`
- 外部类型：`AnalyzeAttrFetchFunc`
- 外部类型：`And`
- 外部类型：`AnlIndexData`
- 外部类型：`Anum_pg_attribute_attstattarget`
- 外部类型：`Anum_pg_statistic_staattnum`
- 外部类型：`Anum_pg_statistic_stacoll1`
- 外部类型：`Anum_pg_statistic_stadistinct`
- 外部类型：`Anum_pg_statistic_stainherit`
- 外部类型：`Anum_pg_statistic_stakind1`
- 外部类型：`Anum_pg_statistic_stanullfrac`
- 外部类型：`Anum_pg_statistic_stanumbers1`
- 外部类型：`Anum_pg_statistic_staop1`
- 外部类型：`Anum_pg_statistic_starelid`
- 外部类型：`Anum_pg_statistic_stavalues1`
- 外部类型：`Anum_pg_statistic_stawidth`
- 外部类型：`Arrange`
- 外部类型：`ArrayType`
- 外部类型：`Assume`
- 外部类型：`At`
- 外部类型：`AttributeOpts`
- 外部类型：`BlockNumber`
- 外部类型：`BufferUsage`
- 外部类型：`Build`
- 外部类型：`BuildIndexInfo`
- 外部类型：`But`
- 外部类型：`Call`
- 外部类型：`Can`
- 外部类型：`CatalogIndexState`
- 外部类型：`Chaudhuri`
- 外部类型：`Check`
- 外部类型：`Clamp`
- 外部类型：`Collapse`
- 外部类型：`Column`
- 外部类型：`CompareScalarsContext`
- 外部类型：`Compute`
- 外部类型：`Conference`
- 外部类型：`Corollary`
- 外部类型：`Count`
- 外部类型：`Create`
- 外部类型：`CurrentMemoryContext`
- 外部类型：`Data`
- 外部类型：`Datum`
- 外部类型：`Decide`
- 外部类型：`Determine`
- 外部类型：`Discard`
- 外部类型：`Do`
- 外部类型：`Don`
- 外部类型：`Done`
- 外部类型：`Duj1`
- 外部类型：`EState`
- 外部类型：`Emit`
- 外部类型：`Empirically`
- 外部类型：`Estimate`
- 外部类型：`Estimated`
- 外部类型：`Evaluate`
- 外部类型：`Every`
- 外部类型：`Exclude`
- 外部类型：`ExprContext`
- 外部类型：`ExprState`
- 外部类型：`Fetch`
- 外部类型：`FmgrInfo`
- 外部类型：`For`
- 外部类型：`FormIndexDatum`
- 外部类型：`Form_pg_attribute`
- 外部类型：`Form_pg_type`
- 外部类型：`Found`
- 外部类型：`Generate`
- 外部类型：`Get`
- 外部类型：`Haas`
- 外部类型：`Having`
- 外部类型：`HeapTuple`
- 外部类型：`Here`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`In`
- 外部类型：`Incomplete`
- 外部类型：`Index`
- 外部类型：`IndexBulkDeleteResult`
- 外部类型：`IndexInfo`
- 外部类型：`IndexVacuumInfo`
- 外部类型：`Initial`
- 外部类型：`Insert`
- 外部类型：`Instead`
- 外部类型：`International`
- 外部类型：`InvalidAttrNumber`
- 外部类型：`InvalidMultiXactId`
- 外部类型：`InvalidOid`
- 外部类型：`InvalidTransactionId`
- 外部类型：`Irel`
- 外部类型：`Is`
- 外部类型：`It`
- 外部类型：`Keep`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Log`
- 外部类型：`Look`
- 外部类型：`Loop`
- 外部类型：`Management`
- 外部类型：`MemoryContext`
- 外部类型：`Might`
- 外部类型：`Motwani`
- 外部类型：`Must`
- 外部类型：`MyBEEntry`
- 外部类型：`MyDatabaseId`
- 外部类型：`Narasayya`
- 外部类型：`Natts_pg_statistic`
- 外部类型：`Need`
- 外部类型：`Never`
- 外部类型：`No`
- 外部类型：`NoLock`
- 外部类型：`Node`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`OffsetNumber`
- 外部类型：`Oid`
- 外部类型：`Open`
- 外部类型：`Otherwise`
- 外部类型：`Our`
- 外部类型：`Overwidth`
- 外部类型：`PGRUsage`
- 外部类型：`PRId64`
- 外部类型：`PRIu64`
- 外部类型：`Pages`
- 外部类型：`Partitioned`
- 外部类型：`PgStat_Counter`
- 外部类型：`Proceedings`
- 外部类型：`Rajeev`
- 外部类型：`Random`
- 外部类型：`Re`
- 外部类型：`Reached`
- 外部类型：`Regular`
- 外部类型：`Relation`
- 外部类型：`Report`
- 外部类型：`Research`
- 外部类型：`Reset`
- 外部类型：`Restore`
- 外部类型：`Roll`
- 外部类型：`RowExclusiveLock`
- 外部类型：`Same`
- 外部类型：`Save`
- 外部类型：`ScalarItem`
- 外部类型：`ScalarMCVItem`
- 外部类型：`See`
- 外部类型：`Seems`
- 外部类型：`Set`
- 外部类型：`Since`
- 外部类型：`So`
- 外部类型：`Sort`
- 外部类型：`SortSupport`
- 外部类型：`SortSupportData`
- 外部类型：`StatisticRelationId`
- 外部类型：`StdAnalyzeData`
- 外部类型：`Stokes`
- 外部类型：`StringInfoData`
- 外部类型：`Supporting`
- 外部类型：`Surajit`
- 外部类型：`Switch`
- 外部类型：`TTSOpsHeapTuple`
- 外部类型：`Taking`
- 外部类型：`Temporary`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`Their`
- 外部类型：`Theorem`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`TimestampDifferenceMilliseconds`
- 外部类型：`TimestampTz`
- 外部类型：`To`
- 外部类型：`Track`
- 外部类型：`TrackItem`
- 外部类型：`TupleDesc`
- 外部类型：`TupleTableSlot`
- 外部类型：`Update`
- 外部类型：`Used`
- 外部类型：`VacAttrStats`
- 外部类型：`VacAttrStatsP`
- 外部类型：`VacuumParams`
- 外部类型：`Vitter`
- 外部类型：`Vivek`
- 外部类型：`WalUsage`
- 外部类型：`Wald`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Yes`
- 外部类型：`columns`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9358c61115` → 本草稿移入 `cases/defect/auto-postgres-9358c61115/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
