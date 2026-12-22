# auto-postgres-9842214668

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9f6cbe516a97b86d400e4a239443cf92d19c8f4c](https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 23（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9f6cbe516a97b86d400e4a239443cf92d19c8f4c (https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2953；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9f6cbe516a97b86d400e4a239443cf92d19c8f4c Fix stopping of unrelated replication workers. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2837,7 +2837,6 @@ DropSubscription(DropSubscriptionStmt *stmt, bool isTopLevel)
 	char	   *subname;
 	char	   *conninfo = NULL;
 	char	   *slotname;
-	List	   *subworkers;
 	ListCell   *lc;
 	char		originname[NAMEDATALEN];
 	char	   *err = NULL;
@@ -2943,14 +2942,7 @@ DropSubscription(DropSubscriptionStmt *stmt, bool isTopLevel)
 	 * New workers won't be started because we hold an exclusive lock on the
 	 * subscription till the end of the transaction.
 	 */
-	subworkers = logicalrep_workers_find(subid, false, true);
-	foreach(lc, subworkers)
-	{
-		LogicalRepWorker *w = (LogicalRepWorker *) lfirst(lc);
-
-		logicalrep_worker_stop(w->type, w->subid, w->relid);
-	}
-	list_free(subworkers);
+	logicalrep_workers_stop(subid);
 
 	/*
 	 * Disallow dropping a subscription that has a conflict log table while it
@@ -3278,8 +3270,6 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 	 */
 	if (OidIsValid(form->subconflictlogrelid))
 	{
-		List	   *subworkers;
-
 		/*
 		 * Stop all the subscription workers before checking for prepared
 		 * transactions or locking the conflict log table. Otherwise, a
@@ -3294,19 +3284,14 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 		 * command later fails (for example, because prepared transactions
 		 * exist), the launcher will simply restart them.
 		 */
-		subworkers = logicalrep_workers_find(form->oid, false, true);
-		foreach_ptr(LogicalRepWorker, w, subworkers)
-			logicalrep_worker_stop(w->type, w->subid, w->relid);
+		logicalrep_workers_stop(form->oid);
 
 		/*
 		 * Reset the apply worker's last-start time so that the launcher will
 		 * restart it without waiting for wal_retrieve_retry_interval, as
 		 * apply_worker_exit() would have done.
 		 */
-		if (subworkers != NIL)
-			ApplyLauncherForgetWorkerStartTime(form->oid);
-
-		list_free(subworkers);
+		ApplyLauncherForgetWorkerStartTime(form->oid);
 
 		/*
 		 * Disallow changing the owner when prepared transactions exist, as a
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`apply_worker_exit`
- 外部函数：`fails`
- 外部函数：`get_rel_relkind`
- 外部函数：`lfirst`
- 外部函数：`list_free`
- 外部函数：`logicalrep_worker_stop`
- 外部函数：`logicalrep_workers_find`
- 大写宏：`NAMEDATALEN`
- 大写宏：`NIL`
- 大写宏：`NULL`
- 大写宏：`RELKIND_SEQUENCE`
- 外部类型：`AccessShareLock`
- 外部类型：`Check`
- 外部类型：`Disallow`
- 外部类型：`InvalidXLogRecPtr`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`LogicalRepWorker`
- 外部类型：`New`
- 外部类型：`Oid`
- 外部类型：`Otherwise`
- 外部类型：`PublicationRelKind`
- 外部类型：`RangeVar`
- 外部类型：`Reset`
- 外部类型：`Stop`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9842214668` → 本草稿移入 `cases/defect/auto-postgres-9842214668/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
