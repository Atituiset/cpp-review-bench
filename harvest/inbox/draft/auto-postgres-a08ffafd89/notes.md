# auto-postgres-a08ffafd89

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#22dd21956ce8eaa96918e530f2fe15143e877399](https://github.com/postgres/postgres/commit/22dd21956ce8eaa96918e530f2fe15143e877399) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 131 |
| 编译错误数（gcc syntax-only） | 51（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #22dd21956ce8eaa96918e530f2fe15143e877399 (https://github.com/postgres/postgres/commit/22dd21956ce8eaa96918e530f2fe15143e877399)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 689；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 22dd21956ce8eaa96918e530f2fe15143e877399 Preserve stats target of extended statistics rebuilt by ALTER TABLE :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -213,6 +213,7 @@ typedef struct AlteredTableInfo
 	List	   *changedStatisticsOids;	/* OIDs of statistics to rebuild */
 	List	   *changedStatisticsDefs;	/* string definitions of same */
 	List	   *changedStatisticsOwners;	/* owners of same */
+	List	   *changedStatisticsTargets;	/* stxstattarget of same, or NULL */
 } AlteredTableInfo;
 
 /* Struct describing one new constraint to check in Phase 3 scan */
@@ -686,8 +687,8 @@ static void RememberStatisticsForRebuilding(Oid stxoid, AlteredTableInfo *tab);
 static void ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab,
 								   LOCKMODE lockmode);
 static void ATPostAlterTypeParse(Oid oldId, Oid oldRelId, Oid refRelId, Oid ownerId,
-								 const char *cmdstring, List **wqueue,
-								 LOCKMODE lockmode, bool rewrite);
+								 Node *stxstattarget, const char *cmdstring,
+								 List **wqueue, LOCKMODE lockmode, bool rewrite);
 static void RebuildConstraintComment(AlteredTableInfo *tab, AlterTablePass pass,
 									 Oid objid, Relation rel, List *domname,
 									 const char *conname);
@@ -16777,6 +16778,8 @@ RememberStatisticsForRebuilding(Oid stxoid, AlteredTableInfo *tab)
 		char	   *defstring = pg_get_statisticsobjdef_string(stxoid);
 		HeapTuple	tup;
 		Form_pg_statistic_ext statext;
+		Datum		target;
+		bool		targetisnull;
 
 		tup = SearchSysCache1(STATEXTOID, ObjectIdGetDatum(stxoid));
 
@@ -16785,6 +16788,10 @@ RememberStatisticsForRebuilding(Oid stxoid, AlteredTableInfo *tab)
 
 		statext = (Form_pg_statistic_ext) GETSTRUCT(tup);
 
+		target = SysCacheGetAttr(STATEXTOID, tup,
+								 Anum_pg_statistic_ext_stxstattarget,
+								 &targetisnull);
+
 		tab->changedStatisticsOids = lappend_oid(tab->changedStatisticsOids,
 												 stxoid);
 		tab->changedStatisticsDefs = lappend(tab->changedStatisticsDefs,
@@ -16793,6 +16800,11 @@ RememberStatisticsForRebuilding(Oid stxoid, AlteredTableInfo *tab)
 		tab->changedStatisticsOwners = lappend_oid(tab->changedStatisticsOwners,
 												   statext->stxowner);
 
+		tab->changedStatisticsTargets =
+			lappend(tab->changedStatisticsTargets,
+					targetisnull ? NULL :
+					(Node *) makeInteger(DatumGetInt16(target)));
+
 		ReleaseSysCache(tup);
 	}
 }
@@ -16812,6 +16824,7 @@ ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab, LOCKMODE lockmode)
 	ListCell   *def_item;
 	ListCell   *oid_item;
 	ListCell   *owner_item;
+	ListCell   *target_item;
 
 	/*
 	 * Collect all the constraints and indexes to drop so we can process them
@@ -16885,7 +16898,7 @@ ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab, LOCKMODE lockmode)
 		if (relid != tab->relid)
 			LockRelationOid(relid, AccessExclusiveLock);
 
-		ATPostAlterTypeParse(oldId, relid, confrelid, InvalidOid,
+		ATPostAlterTypeParse(oldId, relid, confrelid, InvalidOid, NULL,
 							 (char *) lfirst(def_item),
 							 wqueue, lockmode, tab->rewrite);
 	}
@@ -16904,7 +16917,7 @@ ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab, LOCKMODE lockmode)
 		if (relid != tab->relid)
 			LockRelationOid(relid, AccessExclusiveLock);
 
-		ATPostAlterTypeParse(oldId, relid, InvalidOid, InvalidOid,
+		ATPostAlterTypeParse(oldId, relid, InvalidOid, InvalidOid, NULL,
 							 (char *) lfirst(def_item),
 							 wqueue, lockmode, tab->rewrite);
 
@@ -16913,9 +16926,10 @@ ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab, LOCKMODE lockmode)
 	}
 
 	/* add dependencies for new statistics */
-	forthree(oid_item, tab->changedStatisticsOids,
-			 def_item, tab->changedStatisticsDefs,
-			 owner_item, tab->changedStatisticsOwners)
+	forfour(oid_item, tab->changedStatisticsOids,
+			def_item, tab->changedStatisticsDefs,
+			owner_item, tab->changedStatisticsOwners,
+			target_item, tab->changedStatisticsTargets)
 	{
 		Oid			oldId = lfirst_oid(oid_item);
 		Oid			relid;
@@ -16936,8 +16950,9 @@ ATPostAlterTypeCleanup(List **wqueue, AlteredTableInfo *tab, LOCKMODE lockmode)
 			LockRelationOid(relid, ShareUpdateExclusiveLock);
 
 		ATPos
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`constraints`
- 外部函数：`elog`
- 外部函数：`lappend`
- 外部函数：`lappend_oid`
- 外部函数：`lfirst_oid`
- 外部函数：`new_object_addresses`
- 外部函数：`pg_get_statisticsobjdef_string`
- 大写宏：`ACCESS`
- 大写宏：`ADD`
- 大写宏：`ALTER`
- 大写宏：`AT_PASS_ADD_COL`
- 大写宏：`AT_PASS_ADD_CONSTR`
- 大写宏：`AT_PASS_ADD_INDEX`
- 大写宏：`AT_PASS_ADD_INDEXCONSTR`
- 大写宏：`AT_PASS_ADD_OTHERCONSTR`
- 大写宏：`AT_PASS_ALTER_TYPE`
- 大写宏：`AT_PASS_COL_ATTRS`
- 大写宏：`AT_PASS_DROP`
- 大写宏：`AT_PASS_MISC`
- 大写宏：`AT_PASS_OLD_CONSTR`
- 大写宏：`AT_PASS_OLD_INDEX`
- 大写宏：`AT_PASS_SET_EXPRESSION`
- 大写宏：`AT_PASS_UNSET`
- 大写宏：`CHECK`
- 大写宏：`CLUSTER`
- 大写宏：`COLUMN`
- 大写宏：`CONSTROID`
- 大写宏：`DROP`
- 大写宏：`ERROR`
- 大写宏：`EXCLUSION`
- 大写宏：`EXPRESSION`
- 大写宏：`FOREIGN`
- 大写宏：`GETSTRUCT`
- 大写宏：`IDENTITY`
- 大写宏：`KEY`
- 大写宏：`LOCKMODE`
- 大写宏：`LOGGED`
- 大写宏：`METHOD`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`OID`
- 大写宏：`RENAME`
- 大写宏：`REPLICA`
- 大写宏：`SET`
- 大写宏：`STATEXTOID`
- 大写宏：`TYPE`
- 大写宏：`UNLOGGED`
- 大写宏：`UNSET`
- 外部类型：`ATExecCmd`
- 外部类型：`ATRewriteCatalogs`
- 外部类型：`AlterTableCmd`
- 外部类型：`AlteredTableInfo`
- 外部类型：`Collect`
- 外部类型：`Expr`
- 外部类型：`Form_pg_constraint`
- 外部类型：`Form_pg_statistic_ext`
- 外部类型：`HeapTuple`
- 外部类型：`Information`
- 外部类型：`Instead`
- 外部类型：`Its`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Lists`
- 外部类型：`NewColumnValue`
- 外部类型：`NewConstraint`
- 外部类型：`OIDs`
- 外部类型：`ObjectAddress`
- 外部类型：`ObjectAddresses`
- 外部类型：`Objects`
- 外部类型：`Oid`
- 外部类型：`Phase`
- 外部类型：`Phases`
- 外部类型：`Pre`
- 外部类型：`Re`
- 外部类型：`Reason`
- 外部类型：`Relation`
- 外部类型：`Struct`
- 外部类型：`That`
- 外部类型：`This`
- 外部类型：`Transiently`
- 外部类型：`TupleDesc`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-a08ffafd89` → 本草稿移入 `cases/defect/auto-postgres-a08ffafd89/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
