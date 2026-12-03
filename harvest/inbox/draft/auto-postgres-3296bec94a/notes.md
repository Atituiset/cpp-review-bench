# auto-postgres-3296bec94a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#a8224dd1b205c68de154db45aa84e87970dda21b](https://github.com/postgres/postgres/commit/a8224dd1b205c68de154db45aa84e87970dda21b) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a8224dd1b205c68de154db45aa84e87970dda21b (https://github.com/postgres/postgres/commit/a8224dd1b205c68de154db45aa84e87970dda21b)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 689；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a8224dd1b205c68de154db45aa84e87970dda21b Refactor some code in pg_get_replication_slots() and in slot copy :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -304,17 +304,17 @@ pg_get_replication_slots(PG_FUNCTION_ARGS)
 		i = 0;
 		values[i++] = NameGetDatum(&slot_contents.data.name);
 
-		if (slot_contents.data.database == InvalidOid)
+		if (SlotIsPhysical(&slot_contents))
 			nulls[i++] = true;
 		else
 			values[i++] = NameGetDatum(&slot_contents.data.plugin);
 
-		if (slot_contents.data.database == InvalidOid)
+		if (SlotIsPhysical(&slot_contents))
 			values[i++] = CStringGetTextDatum("physical");
 		else
 			values[i++] = CStringGetTextDatum("logical");
 
-		if (slot_contents.data.database == InvalidOid)
+		if (SlotIsPhysical(&slot_contents))
 			nulls[i++] = true;
 		else
 			values[i++] = ObjectIdGetDatum(slot_contents.data.database);
@@ -639,7 +639,7 @@ copy_replication_slot(FunctionCallInfo fcinfo, bool logical_slot)
 {
 	Name		src_name = PG_GETARG_NAME(0);
 	Name		dst_name = PG_GETARG_NAME(1);
-	ReplicationSlot *src = NULL;
+	ReplicationSlot *src;
 	ReplicationSlot first_slot_contents;
 	ReplicationSlot second_slot_contents;
 	XLogRecPtr	src_restart_lsn;
@@ -682,28 +682,20 @@ copy_replication_slot(FunctionCallInfo fcinfo, bool logical_slot)
 	 * managed to create the new slot, we advance the new slot's restart_lsn
 	 * to the source slot's updated restart_lsn the second time we lock it.
 	 */
-	for (int i = 0; i < max_replication_slots + max_repack_replication_slots; i++)
-	{
-		ReplicationSlot *s = &ReplicationSlotCtl->replication_slots[i];
-
-		if (s->in_use && strcmp(NameStr(s->data.name), NameStr(*src_name)) == 0)
-		{
-			/* Copy the slot contents while holding spinlock */
-			SpinLockAcquire(&s->mutex);
-			first_slot_contents = *s;
-			SpinLockRelease(&s->mutex);
-			src = s;
-			break;
-		}
-	}
-
-	LWLockRelease(ReplicationSlotControlLock);
+	src = SearchNamedReplicationSlot(NameStr(*src_name), false);
 
 	if (src == NULL)
 		ereport(ERROR,
 				(errcode(ERRCODE_UNDEFINED_OBJECT),
 				 errmsg("replication slot \"%s\" does not exist", NameStr(*src_name))));
 
+	/* Copy the slot contents while holding spinlock */
+	SpinLockAcquire(&src->mutex);
+	first_slot_contents = *src;
+	SpinLockRelease(&src->mutex);
+
+	LWLockRelease(ReplicationSlotControlLock);
+
 	src_islogical = SlotIsLogical(&first_slot_contents);
 	src_restart_lsn = first_slot_contents.data.restart_lsn;
 	temporary = (first_slot_contents.data.persistency == RS_TEMPORARY);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`strcmp`
- 大写宏：`ERRCODE_UNDEFINED_OBJECT`
- 大写宏：`ERROR`
- 大写宏：`NULL`
- 大写宏：`PG_GETARG_NAME`
- 大写宏：`RS_TEMPORARY`
- 外部类型：`Copy`
- 外部类型：`InvalidOid`
- 外部类型：`Name`
- 外部类型：`ReplicationSlot`
- 外部类型：`ReplicationSlotControlLock`
- 外部类型：`ReplicationSlotCtl`
- 外部类型：`XLogRecPtr`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-3296bec94a` → 本草稿移入 `cases/defect/auto-postgres-3296bec94a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
