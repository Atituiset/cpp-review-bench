# auto-postgres-0821e1cc17

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#65018c398ddeef5c9224b9ad957029cfbbf19e40](https://github.com/postgres/postgres/commit/65018c398ddeef5c9224b9ad957029cfbbf19e40) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 49 |
| 编译错误数（gcc syntax-only） | 26（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #65018c398ddeef5c9224b9ad957029cfbbf19e40 (https://github.com/postgres/postgres/commit/65018c398ddeef5c9224b9ad957029cfbbf19e40)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2792；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 65018c398ddeef5c9224b9ad957029cfbbf19e40 Fix lock ordering and stale reads in DROP/ALTER SUBSCRIPTION. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1731,18 +1731,22 @@ AlterSubscription(ParseState *pstate, AlterSubscriptionStmt *stmt,
 
 	rel = table_open(SubscriptionRelationId, RowExclusiveLock);
 
-	/* Fetch the existing tuple. */
-	tup = SearchSysCacheCopy2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
-							  CStringGetDatum(stmt->subname));
+	/*
+	 * Lock the subscription so nobody else can do anything with it. Use
+	 * get_object_address() in case the subscription was dropped or renamed
+	 * while waiting for the lock. Like RemoveObjects() and RenameSchema(),
+	 * ownership is checked after acquiring the lock.
+	 */
+	myself = get_object_address(OBJECT_SUBSCRIPTION,
+								(Node *) makeString(stmt->subname),
+								NULL, AccessExclusiveLock, false);
+	subid = myself.objectId;
 
+	tup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
 	if (!HeapTupleIsValid(tup))
-		ereport(ERROR,
-				(errcode(ERRCODE_UNDEFINED_OBJECT),
-				 errmsg("subscription \"%s\" does not exist",
-						stmt->subname)));
+		elog(ERROR, "cache lookup failed for subscription %u", subid);
 
 	form = (Form_pg_subscription) GETSTRUCT(tup);
-	subid = form->oid;
 
 	/* must be owner */
 	if (!object_ownercheck(SubscriptionRelationId, subid, GetUserId()))
@@ -1868,16 +1872,11 @@ AlterSubscription(ParseState *pstate, AlterSubscriptionStmt *stmt,
 				 errmsg("password_required=false is superuser-only"),
 				 errhint("Subscriptions with the password_required option set to false may only be created or modified by the superuser.")));
 
-	/* Lock the subscription so nobody else can do anything with it. */
-	LockSharedObject(SubscriptionRelationId, subid, 0, AccessExclusiveLock);
-
 	/* Form a new tuple. */
 	memset(values, 0, sizeof(values));
 	memset(nulls, false, sizeof(nulls));
 	memset(replaces, false, sizeof(replaces));
 
-	ObjectAddressSet(myself, SubscriptionRelationId, subid);
-
 	switch (stmt->kind)
 	{
 		case ALTER_SUBSCRIPTION_OPTIONS:
@@ -2782,33 +2781,36 @@ DropSubscription(DropSubscriptionStmt *stmt, bool isTopLevel)
 	 */
 	rel = table_open(SubscriptionRelationId, RowExclusiveLock);
 
-	tup = SearchSysCache2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
-						  CStringGetDatum(stmt->subname));
-
-	if (!HeapTupleIsValid(tup))
+	/*
+	 * Lock the subscription so nobody else can do anything with it (including
+	 * the replication workers). Use get_object_address() in case the
+	 * subscription was dropped or renamed while waiting for the lock. Like
+	 * RemoveObjects() and RenameSchema(), ownership is checked after
+	 * acquiring the lock.
+	 */
+	myself = get_object_address(OBJECT_SUBSCRIPTION,
+								(Node *) makeString(stmt->subname),
+								NULL, AccessExclusiveLock, stmt->missing_ok);
+	if (!OidIsValid(myself.objectId))
 	{
 		table_close(rel, NoLock);
-
-		if (!stmt->missing_ok)
-			ereport(ERROR,
-					(errcode(ERRCODE_UNDEFINED_OBJECT),
-					 errmsg("subscription \"%s\" does not exist",
-							stmt->subname)));
-		else
-			ereport(NOTICE,
-					(errmsg("subscription \"%s\" does not exist, skipping",
-							stmt->subname)));
-
+		ereport(NOTICE,
+				(errmsg("subscription \"%s\" does not exist, skipping",
+						stmt->subname)));
 		return;
 	}
+	subid = myself.objectId;
+
+	tup = SearchSysCache1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
+	if (!HeapTupleIsValid(tup))
+		elog(ERROR, "cache lookup failed for subscription %u", subid);
 
 	datum = SysCacheGetAttr(SUBSCRIPTIONOID, tup,
 							Anum_pg_subscription_subconninfo, &isnull);
 	if (!isnull)
 		subconninfo = TextDatumGetCString(datum);
 
 	form = (Form_pg_subscription) GETSTRUCT(tup);
-	subid = form->oid;
 	subowner = form->subowner;
 	subserver = form->subserver;
 	subconflictlogrelid = form->subconflictlogrelid;
@@ -2823,12 +2825,6 @@ DropSubscription(DropSubscriptionStmt *stmt, bool isTopLevel)
 	/* DROP hook for the subscription being removed */
 	InvokeObjectDropHook(SubscriptionRelationId, subid, 0);
 
-	/*
-	 * Lock the subscription so nobody else can do anything with it (including

```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`deleteDependencyRecordsForSpecific`
- 外部函数：`elog`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errhint`
- 外部函数：`errmsg`
- 外部函数：`get_qualified_objname`
- 外部函数：`get_rel_name`
- 外部函数：`it`
- 外部函数：`memset`
- 外部函数：`object_ownercheck`
- 外部函数：`performDeletion`
- 外部函数：`table_close`
- 外部函数：`table_open`
- 大写宏：`ALTER_SUBSCRIPTION_OPTIONS`
- 大写宏：`DEPENDENCY_INTERNAL`
- 大写宏：`DROP`
- 大写宏：`ERRCODE_UNDEFINED_OBJECT`
- 大写宏：`ERROR`
- 大写宏：`GETSTRUCT`
- 大写宏：`NOTICE`
- 大写宏：`NULL`
- 大写宏：`PERFORM_DELETION_INTERNAL`
- 大写宏：`PERFORM_DELETION_SKIP_ORIGINAL`
- 大写宏：`PG_CONFLICT_NAMESPACE`
- 大写宏：`RESTRICT`
- 大写宏：`SUBSCRIPTION`
- 大写宏：`SUBSCRIPTIONNAME`
- 大写宏：`SUBSCRIPTIONOID`
- 外部类型：`AccessExclusiveLock`
- 外部类型：`Anum_pg_subscription_subconninfo`
- 外部类型：`Anum_pg_subscription_subname`
- 外部类型：`By`
- 外部类型：`Drop`
- 外部类型：`DropBehavior`
- 外部类型：`Fetch`
- 外部类型：`Form`
- 外部类型：`Form_pg_subscription`
- 外部类型：`Get`
- 外部类型：`Lock`
- 外部类型：`MyDatabaseId`
- 外部类型：`NoLock`
- 外部类型：`ObjectAddress`
- 外部类型：`Oid`
- 外部类型：`RelationRelationId`
- 外部类型：`Remove`
- 外部类型：`RowExclusiveLock`
- 外部类型：`Stop`
- 外部类型：`SubscriptionRelationId`
- 外部类型：`Subscriptions`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-0821e1cc17` → 本草稿移入 `cases/defect/auto-postgres-0821e1cc17/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
