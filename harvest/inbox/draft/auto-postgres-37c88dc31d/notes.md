# auto-postgres-37c88dc31d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#db428715000fc4de77b93bb69ae4cf5e431c5865](https://github.com/postgres/postgres/commit/db428715000fc4de77b93bb69ae4cf5e431c5865) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #db428715000fc4de77b93bb69ae4cf5e431c5865 (https://github.com/postgres/postgres/commit/db428715000fc4de77b93bb69ae4cf5e431c5865)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 470；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT db428715000fc4de77b93bb69ae4cf5e431c5865 Fall back to serial vacuum when out of DSM segments. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -394,6 +394,16 @@ parallel_vacuum_init(Relation rel, Relation *indrels, int nindexes,
 
 	InitializeParallelDSM(pcxt);
 
+	/* If no DSM segment was available, back out (do serial vacuum) */
+	if (pcxt->seg == NULL)
+	{
+		DestroyParallelContext(pcxt);
+		ExitParallelMode();
+		pfree(will_parallel_vacuum);
+		pfree(pvs);
+		return NULL;
+	}
+
 	/* Prepare index vacuum stats */
 	indstats = (PVIndStats *) shm_toc_allocate(pcxt->toc, est_indstats_len);
 	MemSet(indstats, 0, est_indstats_len);
@@ -461,13 +471,9 @@ parallel_vacuum_init(Relation rel, Relation *indrels, int nindexes,
 
 	/*
 	 * Initialize shared cost-based vacuum delay parameters if it's for
-	 * autovacuum and the parallel context has workers. Note that the parallel
-	 * context falls back to the leader's private memory with no workers and
-	 * no segment when the maximum number of DSM segments has been reached.
-	 * There are then no workers to propagate the parameters to, and no
-	 * segment to register the detach callback on.
+	 * autovacuum.
 	 */
-	if (shared->is_autovacuum && pcxt->nworkers > 0)
+	if (shared->is_autovacuum)
 	{
 		parallel_vacuum_set_cost_parameters(&shared->cost_params);
 		pg_atomic_init_u32(&shared->cost_params.generation, 1);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`pg_atomic_init_u32`
- 外部函数：`shm_toc_allocate`
- 外部函数：`worker`
- 大写宏：`DSM`
- 大写宏：`PARALLEL_INDVAC_STATUS_COMPLETED`
- 大写宏：`PARALLEL_INDVAC_STATUS_INITIAL`
- 大写宏：`PARALLEL_INDVAC_STATUS_NEED_BULKDELETE`
- 大写宏：`PARALLEL_INDVAC_STATUS_NEED_CLEANUP`
- 大写宏：`VACUUM`
- 外部类型：`IndexBulkDeleteResult`
- 外部类型：`Individual`
- 外部类型：`Initialize`
- 外部类型：`Note`
- 外部类型：`PVIndStats`
- 外部类型：`PVSharedCostParams`
- 外部类型：`Parallel`
- 外部类型：`Parameters`
- 外部类型：`Prepare`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`These`
- 外部类型：`They`
- 外部类型：`VacuumCostPageDirty`
- 外部类型：`VacuumCostPageHit`
- 外部类型：`VacuumCostPageMiss`
- 外部类型：`slock_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-37c88dc31d` → 本草稿移入 `cases/defect/auto-postgres-37c88dc31d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
