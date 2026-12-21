# auto-postgres-b4a726d215

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#c9bd897066dbd77f62a9c8101e325f561697a686](https://github.com/postgres/postgres/commit/c9bd897066dbd77f62a9c8101e325f561697a686) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c9bd897066dbd77f62a9c8101e325f561697a686 (https://github.com/postgres/postgres/commit/c9bd897066dbd77f62a9c8101e325f561697a686)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 3221；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c9bd897066dbd77f62a9c8101e325f561697a686 Fix ALTER SUBSCRIPTION OWNER TO hang with conflict log tables. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3218,7 +3218,6 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 {
 	Form_pg_subscription form = (Form_pg_subscription) GETSTRUCT(tup);
 	AclResult	aclresult;
-	HeapTuple	curtup = tup;
 #ifdef USE_ASSERT_CHECKING
 	LOCKTAG		tag;
 
@@ -3279,23 +3278,57 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 	 */
 	if (OidIsValid(form->subconflictlogrelid))
 	{
-		Oid			subid = form->oid;
+		List	   *subworkers;
 
-		ATExecChangeOwner(form->subconflictlogrelid, newOwnerId, true,
-						  AccessExclusiveLock);
+		/*
+		 * Stop all the subscription workers before checking for prepared
+		 * transactions or locking the conflict log table. Otherwise, a
+		 * running worker could prepare a new transaction after the check, or
+		 * wait for the subscription lock while holding a lock on the table. A
+		 * worker launched after this point cannot do either, as it blocks in
+		 * InitializeLogRepWorker() on the subscription lock and stays there
+		 * until this transaction ends.
+		 *
+		 * Stopping the workers does no harm, as they would be restarted on an
+		 * ownership change via maybe_reread_subscription() anyway. If the
+		 * command later fails (for example, because prepared transactions
+		 * exist), the launcher will simply restart them.
+		 */
+		subworkers = logicalrep_workers_find(form->oid, false, true);
+		foreach_ptr(LogicalRepWorker, w, subworkers)
+			logicalrep_worker_stop(w->type, w->subid, w->relid);
 
 		/*
-		 * The row may have been updated while we waited for the lock, so
-		 * update its current version.
+		 * Reset the apply worker's last-start time so that the launcher will
+		 * restart it without waiting for wal_retrieve_retry_interval, as
+		 * apply_worker_exit() would have done.
 		 */
-		curtup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
-		if (!HeapTupleIsValid(curtup))
-			elog(ERROR, "cache lookup failed for subscription %u", subid);
-		form = (Form_pg_subscription) GETSTRUCT(curtup);
+		if (subworkers != NIL)
+			ApplyLauncherForgetWorkerStartTime(form->oid);
+
+		list_free(subworkers);
+
+		/*
+		 * Disallow changing the owner when prepared transactions exist, as a
+		 * prepared transaction may hold a lock on the conflict log table that
+		 * cannot be released while we hold the subscription lock. See
+		 * DropSubscription() for details.
+		 */
+		if (form->subtwophasestate != LOGICALREP_TWOPHASE_STATE_DISABLED &&
+			LookupGXactBySubid(form->oid))
+			ereport(ERROR,
+					errcode(ERRCODE_OBJECT_NOT_IN_PREREQUISITE_STATE),
+					errmsg("cannot change owner of subscription \"%s\" when prepared transactions exist",
+						   NameStr(form->subname)),
+					errdetail("A prepared transaction of the subscription may hold a lock on the subscription's conflict log table."),
+					errhint("Resolve these transactions and try again."));
+
+		ATExecChangeOwner(form->subconflictlogrelid, newOwnerId, true,
+						  AccessExclusiveLock);
 	}
 
 	form->subowner = newOwnerId;
-	CatalogTupleUpdate(rel, &curtup->t_self, curtup);
+	CatalogTupleUpdate(rel, &tup->t_self, tup);
 
 	/* Update owner dependency reference */
 	changeDependencyOnOwner(SubscriptionRelationId,
@@ -3308,9 +3341,6 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 	/* Wake up related background processes to handle this change quickly. */
 	ApplyLauncherWakeupAtCommit();
 	LogicalRepWorkersWakeupAtCommit(form->oid);
-
-	if (curtup != tup)
-		heap_freetuple(curtup);
 }
 
 /*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`changeDependencyOnOwner`
- 外部函数：`elog`
- 外部函数：`heap_freetuple`
- 大写宏：`ERROR`
- 大写宏：`GETSTRUCT`
- 大写宏：`LOCKTAG`
- 大写宏：`SUBSCRIPTIONOID`
- 大写宏：`USE_ASSERT_CHECKING`
- 外部类型：`AccessExclusiveLock`
- 外部类型：`AclResult`
- 外部类型：`Form_pg_subscription`
- 外部类型：`HeapTuple`
- 外部类型：`Oid`
- 外部类型：`SubscriptionRelationId`
- 外部类型：`The`
- 外部类型：`Update`
- 外部类型：`Wake`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-b4a726d215` → 本草稿移入 `cases/defect/auto-postgres-b4a726d215/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
