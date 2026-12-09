# auto-postgres-81ff9355fb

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
| 外部依赖数（dep_count） | 13 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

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
@@ -6789,10 +6789,15 @@ StartupXLOG(void)
 	XLogCtl->lastSegSwitchTime = (pg_time_t) time(NULL);
 	XLogCtl->lastSegSwitchLSN = EndOfLog;
 
-	/* also initialize latestCompletedXid, to nextXid - 1 */
+	/*
+	 * Also initialize latestCompletedXid to nextXid - 1.  This can change
+	 * snapshot xmax, so invalidate any snapshots cached by hot standby
+	 * backends.
+	 */
 	LWLockAcquire(ProcArrayLock, LW_EXCLUSIVE);
 	TransamVariables->latestCompletedXid = TransamVariables->nextXid;
 	FullTransactionIdRetreat(&TransamVariables->latestCompletedXid);
+	TransamVariables->xactCompletionCount++;
 	LWLockRelease(ProcArrayLock);
 
 	/*
@@ -6926,13 +6931,23 @@ StartupXLOG(void)
 	LWLockAcquire(ControlFileLock, LW_EXCLUSIVE);
 	ControlFile->state = DB_IN_PRODUCTION;
 
+	LWLockAcquire(ProcArrayLock, LW_EXCLUSIVE);
 	SpinLockAcquire(&XLogCtl->info_lck);
 	ControlFile->data_checksum_version = XLogCtl->data_checksum_version;
 	ControlFile->data_checksum_lsn = XLogCtl->data_checksum_lsn;
 	ControlFile->data_checksum_is_local = XLogCtl->data_checksum_is_local;
 	XLogCtl->SharedRecoveryState = RECOVERY_STATE_DONE;
 	SpinLockRelease(&XLogCtl->info_lck);
 
+	/*
+	 * With SharedRecoveryState set to RECOVERY_STATE_DONE, new snapshots use
+	 * ProcArray instead of KnownAssignedXids and can have a later xmin.
+	 * Invalidate cached snapshots so a backend cannot take such a snapshot
+	 * and then reuse a recovery snapshot with an older xmin.
+	 */
+	TransamVariables->xactCompletionCount++;
+	LWLockRelease(ProcArrayLock);
+
 	UpdateControlFile();
 	LWLockRelease(ControlFileLock);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`time`
- 外部函数：`update_controlfile`
- 大写宏：`DB_IN_PRODUCTION`
- 大写宏：`LW_EXCLUSIVE`
- 大写宏：`NULL`
- 大写宏：`RECOVERY_STATE_DONE`
- 外部类型：`ControlFile`
- 外部类型：`ControlFileLock`
- 外部类型：`DataDir`
- 外部类型：`EndOfLog`
- 外部类型：`ProcArrayLock`
- 外部类型：`SharedRecoveryState`
- 外部类型：`TransamVariables`
- 外部类型：`XLogCtl`
- 外部类型：`pg_time_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-81ff9355fb` → 本草稿移入 `cases/defect/auto-postgres-81ff9355fb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
