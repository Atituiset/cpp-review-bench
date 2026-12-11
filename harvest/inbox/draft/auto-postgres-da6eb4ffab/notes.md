# auto-postgres-da6eb4ffab

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#fc378a784f2500b73ea5c3d16aabb23fb2ae34e7](https://github.com/postgres/postgres/commit/fc378a784f2500b73ea5c3d16aabb23fb2ae34e7) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 39 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #fc378a784f2500b73ea5c3d16aabb23fb2ae34e7 (https://github.com/postgres/postgres/commit/fc378a784f2500b73ea5c3d16aabb23fb2ae34e7)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT fc378a784f2500b73ea5c3d16aabb23fb2ae34e7 Fix comment of GetOldestUnsummarizedLSN() :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -530,11 +530,12 @@ GetWalSummarizerState(TimeLineID *summarized_tli, XLogRecPtr *summarized_lsn,
  * Get the oldest LSN in this server's timeline history that has not yet been
  * summarized, and update shared memory state as appropriate.
  *
- * If *tli != NULL, it will be set to the TLI for the LSN that is returned.
+ * If tli != NULL, it will be set to the TLI for the LSN that is returned.
  *
- * If *lsn_is_exact != NULL, it will be set to true if the returned LSN is
- * necessarily the start of a WAL record and false if it's just the beginning
- * of a WAL segment.
+ * If lsn_is_exact != NULL, it will be set to true if the returned LSN can be
+ * used directly to start reading WAL records, or false if we need to search
+ * forward for the start of the next record.  Note that the LSN can be exact
+ * even if it points to the beginning of a WAL page.
  */
 XLogRecPtr
 GetOldestUnsummarizedLSN(TimeLineID *tli, bool *lsn_is_exact)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg_internal`
- 外部函数：`lfirst`
- 外部函数：`list_length`
- 外部函数：`list_nth`
- 外部函数：`readTimeLineHistory`
- 大写宏：`ERRCODE_INTERNAL_ERROR`
- 大写宏：`ERROR`
- 大写宏：`LSN`
- 大写宏：`LW_EXCLUSIVE`
- 大写宏：`LW_SHARED`
- 大写宏：`NULL`
- 大写宏：`TLI`
- 大写宏：`WAL`
- 外部类型：`After`
- 外部类型：`Also`
- 外部类型：`Compute`
- 外部类型：`Don`
- 外部类型：`Find`
- 外部类型：`Get`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`InvalidXLogRecPtr`
- 外部类型：`It`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`Note`
- 外部类型：`Otherwise`
- 外部类型：`Our`
- 外部类型：`So`
- 外部类型：`TimeLineHistoryEntry`
- 外部类型：`TimeLineID`
- 外部类型：`WALSummarizerLock`
- 外部类型：`WalSummarizerCtl`
- 外部类型：`WalSummaryFile`
- 外部类型：`We`
- 外部类型：`What`
- 外部类型：`XLogRecPtr`
- 外部类型：`XLogSegNo`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-da6eb4ffab` → 本草稿移入 `cases/defect/auto-postgres-da6eb4ffab/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
