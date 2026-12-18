# auto-postgres-ae83c0fbbb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#72d05da5902a1bff3fdbe4dd6d9d322ff80d5758](https://github.com/postgres/postgres/commit/72d05da5902a1bff3fdbe4dd6d9d322ff80d5758) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #72d05da5902a1bff3fdbe4dd6d9d322ff80d5758 (https://github.com/postgres/postgres/commit/72d05da5902a1bff3fdbe4dd6d9d322ff80d5758)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 3225；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 72d05da5902a1bff3fdbe4dd6d9d322ff80d5758 Fix deadlock between subscription ownership changes and other commands. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3208,27 +3208,33 @@ ReplicationSlotDropAtPubNode(WalReceiverConn *wrconn, char *slotname, bool missi
 }
 
 /*
- * Internal workhorse for changing a subscription owner
+ * Internal workhorse for changing a subscription owner.
+ *
+ * Caller must have already verified that the subscription belongs to the
+ * current database and acquired AccessExclusiveLock on it.
  */
 static void
 AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 {
-	Form_pg_subscription form;
+	Form_pg_subscription form = (Form_pg_subscription) GETSTRUCT(tup);
 	AclResult	aclresult;
 	HeapTuple	curtup = tup;
-
-	form = (Form_pg_subscription) GETSTRUCT(tup);
+#ifdef USE_ASSERT_CHECKING
+	LOCKTAG		tag;
 
 	/* Must only alter subscriptions belonging to the current database. */
 	Assert(form->subdbid == MyDatabaseId);
-
-	if (form->subowner == newOwnerId)
-		return;
+	SET_LOCKTAG_OBJECT(tag, InvalidOid, SubscriptionRelationId, form->oid, 0);
+	Assert(LockHeldByMe(&tag, AccessExclusiveLock, true));
+#endif
 
 	if (!object_ownercheck(SubscriptionRelationId, form->oid, GetUserId()))
 		aclcheck_error(ACLCHECK_NOT_OWNER, OBJECT_SUBSCRIPTION,
 					   NameStr(form->subname));
 
+	if (form->subowner == newOwnerId)
+		return;
+
 	/*
 	 * Don't allow non-superuser modification of a subscription with
 	 * password_required=false.
@@ -3268,12 +3274,8 @@ AlterSubscriptionOwner_internal(Relation rel, HeapTuple tup, Oid newOwnerId)
 
 	/*
 	 * Update owner of the conflict log table first, if it exists, before
-	 * updating the subscription's row. Changing its owner can wait for a
-	 * prepared transaction of this subscription that holds a lock on it. If
-	 * we had already updated the row, the apply worker could wait for us when
-	 * it updates the row itself, e.g. to disable the subscription after an
-	 * error, while we wait for the prepared transaction to be resolved by the
-	 * apply worker.
+	 * updating the subscription's row, keeping the lock acquisition order
+	 * consistent with ALTER SUBSCRIPTION and DROP SUBSCRIPTION.
 	 */
 	if (OidIsValid(form->subconflictlogrelid))
 	{
@@ -3321,25 +3323,26 @@ AlterSubscriptionOwner(const char *name, Oid newOwnerId)
 	HeapTuple	tup;
 	Relation	rel;
 	ObjectAddress address;
-	Form_pg_subscription form;
 
 	rel = table_open(SubscriptionRelationId, RowExclusiveLock);
 
-	tup = SearchSysCacheCopy2(SUBSCRIPTIONNAME, ObjectIdGetDatum(MyDatabaseId),
-							  CStringGetDatum(name));
+	/*
+	 * Lock the subscription so nobody else can do anything with it. Use
+	 * get_object_address() in case the subscription was dropped or renamed
+	 * while waiting for the lock. Like RemoveObjects() and RenameSchema(),
+	 * ownership is checked after acquiring the lock.
+	 */
+	address = get_object_address(OBJECT_SUBSCRIPTION,
+								 (Node *) makeString(pstrdup(name)),
+								 NULL, AccessExclusiveLock, false);
+	subid = address.objectId;
 
+	tup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
 	if (!HeapTupleIsValid(tup))
-		ereport(ERROR,
-				(errcode(ERRCODE_UNDEFINED_OBJECT),
-				 errmsg("subscription \"%s\" does not exist", name)));
-
-	form = (Form_pg_subscription) GETSTRUCT(tup);
-	subid = form->oid;
+		elog(ERROR, "cache lookup failed for subscription %u", subid);
 
 	AlterSubscriptionOwner_internal(rel, tup, newOwnerId);
 
-	ObjectAddressSet(address, SubscriptionRelationId, subid);
-
 	heap_freetuple(tup);
 
 	table_close(rel, RowExclusiveLock);
@@ -3355,26 +3358,14 @@ AlterSubscriptionOwner_oid(Oid subid, Oid newOwnerId)
 {
 	HeapTuple	tup;
 	Relation	rel;
-	Form_pg_subscription form;
 
 	rel = table_open(SubscriptionRelationId, RowExclusiveLock);
 
 	tup = SearchSysCacheCopy1(SUBSCRIPTIONOID, ObjectIdGetDatum(subid));
-
 	if (!HeapTupleIsValid(tup))
-		ereport(ERROR,
-				(errcode(ERRCODE_UNDEFINED_OBJECT),
-				 errmsg("subscription with OID %u does not exist", subid)));
-
-	form = (Form_pg_subscription) GETSTRUCT(tup);
+		elog(ERROR, "cache lookup failed for subscription %u", subid);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`aclcheck_error`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`heap_freetuple`
- 外部函数：`object_ownercheck`
- 外部函数：`table_close`
- 外部函数：`table_open`
- 大写宏：`ACLCHECK_NOT_OWNER`
- 大写宏：`ERRCODE_UNDEFINED_OBJECT`
- 大写宏：`ERROR`
- 大写宏：`GETSTRUCT`
- 大写宏：`OBJECT_SUBSCRIPTION`
- 大写宏：`OID`
- 大写宏：`SUBSCRIPTIONNAME`
- 大写宏：`SUBSCRIPTIONOID`
- 外部类型：`AclResult`
- 外部类型：`Changing`
- 外部类型：`Don`
- 外部类型：`Form_pg_subscription`
- 外部类型：`HeapTuple`
- 外部类型：`If`
- 外部类型：`Internal`
- 外部类型：`Must`
- 外部类型：`MyDatabaseId`
- 外部类型：`ObjectAddress`
- 外部类型：`Oid`
- 外部类型：`Relation`
- 外部类型：`RowExclusiveLock`
- 外部类型：`SubscriptionRelationId`
- 外部类型：`Update`
- 外部类型：`While`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-ae83c0fbbb` → 本草稿移入 `cases/defect/auto-postgres-ae83c0fbbb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
