# auto-postgres-59d9be459d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#1b7e95c5d76d4945cb60d1697a3a0846e52e35ce](https://github.com/postgres/postgres/commit/1b7e95c5d76d4945cb60d1697a3a0846e52e35ce) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1b7e95c5d76d4945cb60d1697a3a0846e52e35ce (https://github.com/postgres/postgres/commit/1b7e95c5d76d4945cb60d1697a3a0846e52e35ce)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1b7e95c5d76d4945cb60d1697a3a0846e52e35ce Check privileges before locking partitions/children in VACUUM. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1008,9 +1008,11 @@ expand_vacuum_rel(VacuumRelation *vrel, MemoryContext vac_context,
 		 * returned by find_all_inheritors() includes the passed-in OID, so we
 		 * have to skip that.  There's no point in taking locks on the
 		 * individual partitions or child tables yet, and doing so would just
-		 * add unnecessary deadlock risk.  For this last reason, we do not yet
-		 * check the ownership of the partitions/tables, which get added to
-		 * the list to process.  Ownership will be checked later on anyway.
+		 * add unnecessary deadlock risk.  However, we do check privileges now
+		 * in an attempt to keep vacuum_rel() and analyze_rel() from locking
+		 * relations that the user isn't permitted to process.  Note that
+		 * privileges might change before we process each relation, so they
+		 * are checked again after locking.
 		 */
 		if (include_children)
 		{
@@ -1020,10 +1022,24 @@ expand_vacuum_rel(VacuumRelation *vrel, MemoryContext vac_context,
 			foreach(part_lc, part_oids)
 			{
 				Oid			part_oid = lfirst_oid(part_lc);
+				HeapTuple	part_tuple;
+				Form_pg_class part_form;
+				bool		permitted;
 
 				if (part_oid == relid)
 					continue;	/* ignore original table */
 
+				part_tuple = SearchSysCache1(RELOID, ObjectIdGetDatum(part_oid));
+				if (!HeapTupleIsValid(part_tuple))
+					continue;	/* concurrently dropped */
+				part_form = (Form_pg_class) GETSTRUCT(part_tuple);
+
+				permitted = vacuum_is_permitted_for_relation(part_oid, part_form,
+															 options, true);
+				ReleaseSysCache(part_tuple);
+				if (!permitted)
+					continue;
+
 				/*
 				 * We omit a RangeVar since it wouldn't be appropriate to
 				 * complain about failure to open one of these relations
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`lfirst_oid`
- 大写宏：`OID`
- 外部类型：`For`
- 外部类型：`Oid`
- 外部类型：`Ownership`
- 外部类型：`RangeVar`
- 外部类型：`There`
- 外部类型：`We`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-postgres-59d9be459d` → 本草稿移入 `cases/defect/auto-postgres-59d9be459d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
