# auto-postgres-16c1ca5fc4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#4e088f253bfb66b5ffd3b65742bb9e003fece614](https://github.com/postgres/postgres/commit/4e088f253bfb66b5ffd3b65742bb9e003fece614) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4e088f253bfb66b5ffd3b65742bb9e003fece614 (https://github.com/postgres/postgres/commit/4e088f253bfb66b5ffd3b65742bb9e003fece614)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4e088f253bfb66b5ffd3b65742bb9e003fece614 Fix snapshot cache invalidation at the end of recovery :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2051,11 +2051,12 @@ GetSnapshotDataReuse(Snapshot snapshot)
 	 * contents:
 	 *
 	 * As explained in transam/README, the set of xids considered running by
-	 * GetSnapshotData() cannot change while ProcArrayLock is held. Snapshot
-	 * contents only depend on transactions with xids and xactCompletionCount
-	 * is incremented whenever a transaction with an xid finishes (while
-	 * holding ProcArrayLock exclusively). Thus the xactCompletionCount check
-	 * ensures we would detect if the snapshot would have changed.
+	 * GetSnapshotData() cannot change while ProcArrayLock is held.
+	 * xactCompletionCount is incremented whenever a transaction with an xid
+	 * finishes, and during end-of-recovery processing when snapshot contents
+	 * may change.  These changes and the counter increments are protected by
+	 * ProcArrayLock in exclusive mode, so an unchanged counter means that the
+	 * snapshot contents can be reused.
 	 *
 	 * As the snapshot contents are the same as it was before, it is safe to
 	 * re-enter the snapshot's xmin into the PGPROC array. None of the rows
@@ -2335,11 +2336,9 @@ GetSnapshotData(Snapshot snapshot)
 		 * depending upon when the snapshot was taken, or change normal
 		 * snapshot processing so it matches.
 		 *
-		 * Note: It is possible for recovery to end before we finish taking
-		 * the snapshot, and for newly assigned transaction ids to be added to
-		 * the ProcArray.  xmax cannot change while we hold ProcArrayLock, so
-		 * those newly added transaction ids would be filtered away, so we
-		 * need not be concerned about them.
+		 * Recovery cannot end while we hold ProcArrayLock, since
+		 * StartupXLOG() acquires it exclusively when setting
+		 * SharedRecoveryState to RECOVERY_STATE_DONE.
 		 */
 		subcount = KnownAssignedXidsGetAndSetXmin(snapshot->subxip, &xmin,
 												  xmax);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`finishes`
- 外部函数：`pg_read_barrier`
- 大写宏：`PGPROC`
- 大写宏：`README`
- 大写宏：`XID`
- 外部类型：`Add`
- 外部类型：`As`
- 外部类型：`Fetch`
- 外部类型：`Filter`
- 外部类型：`It`
- 外部类型：`KnownAssignedXids`
- 外部类型：`KnownAssignedXidsAdd`
- 外部类型：`KnownAssignedXidsValid`
- 外部类型：`None`
- 外部类型：`Note`
- 外部类型：`Only`
- 外部类型：`ProcArray`
- 外部类型：`ProcArrayLock`
- 外部类型：`Skip`
- 外部类型：`Snapshot`
- 外部类型：`Thus`
- 外部类型：`TransactionId`
- 外部类型：`Update`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-16c1ca5fc4` → 本草稿移入 `cases/defect/auto-postgres-16c1ca5fc4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
