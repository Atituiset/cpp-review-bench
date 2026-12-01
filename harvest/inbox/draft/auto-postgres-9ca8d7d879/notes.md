# auto-postgres-9ca8d7d879

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#00f270198828c57b764f60465c439a56cbd6e33a](https://github.com/postgres/postgres/commit/00f270198828c57b764f60465c439a56cbd6e33a) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 22（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #00f270198828c57b764f60465c439a56cbd6e33a (https://github.com/postgres/postgres/commit/00f270198828c57b764f60465c439a56cbd6e33a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 14810；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 00f270198828c57b764f60465c439a56cbd6e33a Add precheck for referencing rows when adding a FOREIGN KEY :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -14801,20 +14801,6 @@ validateForeignKeyConstraint(char *conname,
 	trig.tginitdeferred = false;
 	/* we needn't fill in remaining fields */
 
-	/*
-	 * See if we can do it with a single LEFT JOIN query.  A false result
-	 * indicates we must proceed with the fire-the-trigger method. We can't do
-	 * a LEFT JOIN for temporal FKs yet, but we can once we support temporal
-	 * left joins.
-	 */
-	if (!hasperiod && RI_Initial_Check(&trig, rel, pkrel))
-		return;
-
-	/*
-	 * Scan through each tuple, calling RI_FKey_check_ins (insert trigger) as
-	 * if that tuple had just been inserted.  If any of those fail, it should
-	 * ereport(ERROR) and that's that.
-	 */
 	snapshot = RegisterSnapshot(GetLatestSnapshot());
 	slot = table_slot_create(rel, NULL);
 	scan = table_beginscan(rel, snapshot, 0, NULL,
@@ -14824,7 +14810,33 @@ validateForeignKeyConstraint(char *conname,
 									  ALLOCSET_SMALL_SIZES);
 	oldcxt = MemoryContextSwitchTo(perTupCxt);
 
-	while (table_scan_getnextslot(scan, ForwardScanDirection, slot))
+	/*
+	 * For non-temporal FKs, we use a LEFT JOIN SPI query to check for foreign
+	 * key violations, checking if the referencing table contains rows not in
+	 * the referenced table.  Because creating foreign keys on empty tables is
+	 * common, it's worth checking to see if the referencing table has any
+	 * rows before we go to the trouble of running the SPI query.  If the
+	 * referenced table is partitioned, then the SPI query can be expensive to
+	 * plan and go through executor startup/shutdown, so checking for 0 rows
+	 * can be a significant shortcut.
+	 */
+	if (!table_scan_getnextslot(scan, ForwardScanDirection, slot))
+		goto cleanup;
+
+	/*
+	 * A false result from RI_Initial_Check() indicates we must proceed with
+	 * the fire-the-trigger method.  We can't do a LEFT JOIN for temporal FKs
+	 * yet, but we can once we support temporal left joins.
+	 */
+	if (!hasperiod && RI_Initial_Check(&trig, rel, pkrel))
+		goto cleanup;
+
+	/*
+	 * Scan through each tuple, calling RI_FKey_check_ins (insert trigger) as
+	 * if that tuple had just been inserted.  If any of those fail, it should
+	 * ereport(ERROR) and that's that.
+	 */
+	do
 	{
 		LOCAL_FCINFO(fcinfo, 0);
 		TriggerData trigdata = {0};
@@ -14853,8 +14865,9 @@ validateForeignKeyConstraint(char *conname,
 		RI_FKey_check_ins(fcinfo);
 
 		MemoryContextReset(perTupCxt);
-	}
+	} while (table_scan_getnextslot(scan, ForwardScanDirection, slot));
 
+cleanup:
 	MemoryContextSwitchTo(oldcxt);
 	MemoryContextDelete(perTupCxt);
 	table_endscan(scan);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`ereport`
- 外部函数：`table_beginscan`
- 外部函数：`table_endscan`
- 外部函数：`table_scan_getnextslot`
- 外部函数：`table_slot_create`
- 大写宏：`ALLOCSET_SMALL_SIZES`
- 大写宏：`ERROR`
- 大写宏：`JOIN`
- 大写宏：`LEFT`
- 大写宏：`LOCAL_FCINFO`
- 大写宏：`NULL`
- 外部类型：`FKs`
- 外部类型：`ForwardScanDirection`
- 外部类型：`If`
- 外部类型：`Scan`
- 外部类型：`See`
- 外部类型：`TriggerData`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9ca8d7d879` → 本草稿移入 `cases/defect/auto-postgres-9ca8d7d879/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
