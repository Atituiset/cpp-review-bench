# auto-postgres-5522ee3ae3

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
| 外部依赖数（dep_count） | 45 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #72d05da5902a1bff3fdbe4dd6d9d322ff80d5758 (https://github.com/postgres/postgres/commit/72d05da5902a1bff3fdbe4dd6d9d322ff80d5758)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 72d05da5902a1bff3fdbe4dd6d9d322ff80d5758 Fix deadlock between subscription ownership changes and other commands. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1697,6 +1697,56 @@ shdepReassignOwned(List *roleids, Oid newrole)
 							break;
 						}
 					}
+					else if (sdepForm->classid == SubscriptionRelationId)
+					{
+						HeapTuple	subtup;
+						Oid			subdbid;
+
+						subtup = SearchSysCache1(SUBSCRIPTIONOID,
+												 ObjectIdGetDatum(sdepForm->objid));
+						if (!HeapTupleIsValid(subtup))
+							break;
+						subdbid = ((Form_pg_subscription) GETSTRUCT(subtup))->subdbid;
+						ReleaseSysCache(subtup);
+
+						/*
+						 * Don't process subscriptions belonging to other
+						 * databases. While pg_subscription is a shared
+						 * catalog, subscriptions refer to db-local objects
+						 * which exist only in the database identified by
+						 * subdbid.
+						 */
+						if (subdbid != MyDatabaseId)
+							break;
+
+						/*
+						 * Lock the subscription so nobody else can do
+						 * anything with it (including the replication
+						 * workers), and recheck the dependency in case the
+						 * subscription was dropped or reassigned while
+						 * waiting.
+						 *
+						 * We visit objects in pg_shdepend scan order, so we
+						 * may lock the subscription before or after its
+						 * subscribed relations. This can deadlock with the
+						 * synchronization workers. A tablesync worker locks
+						 * its table and then the subscription. A sequencesync
+						 * worker keeps the subscription lock while it moves
+						 * on to the next sequence in its batch. Such
+						 * deadlocks are rare and detected normally, so we
+						 * don't try to avoid them.
+						 */
+						LockSharedObject(SubscriptionRelationId,
+										 sdepForm->objid, 0,
+										 AccessExclusiveLock);
+						if (!systable_recheck_tuple(scan, tuple))
+						{
+							UnlockSharedObject(SubscriptionRelationId,
+											   sdepForm->objid, 0,
+											   AccessExclusiveLock);
+							break;
+						}
+					}
 					shdepReassignOwned_Owner(sdepForm, roleid, newrole);
 					break;
 				case SHARED_DEPENDENCY_INITACL:
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`elog`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`have_createdb_privilege`
- 大写宏：`ALTER`
- 大写宏：`DROP`
- 大写宏：`ERRCODE_INSUFFICIENT_PRIVILEGE`
- 大写宏：`ERROR`
- 大写宏：`OWNED`
- 大写宏：`OWNER`
- 大写宏：`REASSIGN`
- 大写宏：`SHARED_DEPENDENCY_INITACL`
- 外部类型：`ACLs`
- 外部类型：`AccessExclusiveLock`
- 外部类型：`CollationRelationId`
- 外部类型：`ConversionRelationId`
- 外部类型：`DatabaseRelationId`
- 外部类型：`DefaultAclRelationId`
- 外部类型：`EventTriggerRelationId`
- 外部类型：`ExtensionRelationId`
- 外部类型：`ForeignDataWrapperRelationId`
- 外部类型：`ForeignServerRelationId`
- 外部类型：`Form_pg_shdepend`
- 外部类型：`Generic`
- 外部类型：`Ignore`
- 外部类型：`Issue`
- 外部类型：`LanguageRelationId`
- 外部类型：`LargeObjectRelationId`
- 外部类型：`NamespaceRelationId`
- 外部类型：`Oid`
- 外部类型：`OperatorClassRelationId`
- 外部类型：`OperatorFamilyRelationId`
- 外部类型：`OperatorRelationId`
- 外部类型：`Pass`
- 外部类型：`ProcedureRelationId`
- 外部类型：`PublicationRelationId`
- 外部类型：`RelationRelationId`
- 外部类型：`StatisticExtRelationId`
- 外部类型：`SubscriptionRelationId`
- 外部类型：`TSConfigRelationId`
- 外部类型：`TSDictionaryRelationId`
- 外部类型：`TableSpaceRelationId`
- 外部类型：`TypeRelationId`
- 外部类型：`UserMappingRelationId`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-5522ee3ae3` → 本草稿移入 `cases/defect/auto-postgres-5522ee3ae3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
