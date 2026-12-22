# auto-postgres-115af37286

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9f6cbe516a97b86d400e4a239443cf92d19c8f4c](https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 39 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9f6cbe516a97b86d400e4a239443cf92d19c8f4c (https://github.com/postgres/postgres/commit/9f6cbe516a97b86d400e4a239443cf92d19c8f4c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9f6cbe516a97b86d400e4a239443cf92d19c8f4c Fix stopping of unrelated replication workers. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -274,6 +274,7 @@ extern bool logicalrep_worker_launch(LogicalRepWorkerType wtype,
 									 bool retain_dead_tuples);
 extern void logicalrep_worker_stop(LogicalRepWorkerType wtype, Oid subid,
 								   Oid relid);
+extern void logicalrep_workers_stop(Oid subid);
 extern void logicalrep_pa_worker_stop(ParallelApplyWorkerInfo *winfo);
 extern void logicalrep_worker_wakeup(LogicalRepWorkerType wtype, Oid subid,
 									 Oid relid);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`commands`
- 外部函数：`logicalrep_pa_worker_stop`
- 外部函数：`logicalrep_worker_stop`
- 外部函数：`logicalrep_worker_wakeup`
- 大写宏：`FS_EMPTY`
- 大写宏：`FS_READY`
- 大写宏：`FS_SERIALIZE_DONE`
- 大写宏：`FS_SERIALIZE_IN_PROGRESS`
- 大写宏：`PARALLEL_TRANS_FINISHED`
- 大写宏：`PARALLEL_TRANS_STARTED`
- 大写宏：`PARALLEL_TRANS_UNKNOWN`
- 大写宏：`PARTIAL_SERIALIZE`
- 大写宏：`STREAM_ABORT`
- 大写宏：`STREAM_COMMIT`
- 大写宏：`STREAM_PREPARE`
- 大写宏：`WORKERTYPE_APPLY`
- 大写宏：`WORKERTYPE_PARALLEL_APPLY`
- 大写宏：`WORKERTYPE_SEQUENCESYNC`
- 大写宏：`WORKERTYPE_TABLESYNC`
- 大写宏：`WORKERTYPE_UNKNOWN`
- 外部类型：`After`
- 外部类型：`False`
- 外部类型：`FileSet`
- 外部类型：`Indicates`
- 外部类型：`Information`
- 外部类型：`LogicalRepWorker`
- 外部类型：`Oid`
- 外部类型：`ParallelApplyWorkerInfo`
- 外部类型：`ParallelApplyWorkerShared`
- 外部类型：`SharedFileSet`
- 外部类型：`State`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`This`
- 外部类型：`TransactionId`
- 外部类型：`True`
- 外部类型：`XLogRecPtr`
- 外部类型：`XactLastCommitEnd`
- 外部类型：`slock_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-115af37286` → 本草稿移入 `cases/defect/auto-postgres-115af37286/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
