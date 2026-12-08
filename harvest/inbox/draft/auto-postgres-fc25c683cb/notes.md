# auto-postgres-fc25c683cb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#4562b005fdce8cb72f4cc05df821a21c9631a23f](https://github.com/postgres/postgres/commit/4562b005fdce8cb72f4cc05df821a21c9631a23f) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 42 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4562b005fdce8cb72f4cc05df821a21c9631a23f (https://github.com/postgres/postgres/commit/4562b005fdce8cb72f4cc05df821a21c9631a23f)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4562b005fdce8cb72f4cc05df821a21c9631a23f Advance minRecoveryPoint before writing 2PC state in recovery :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1884,6 +1884,15 @@ CheckPointTwoPhase(XLogRecPtr redo_horizon)
 			char	   *buf;
 			size_t		len;
 
+			/*
+			 * A two-phase file must not reach disk before its PREPARE WAL
+			 * record, so issue an extra flush.  This matters during recovery,
+			 * so as the minimum recovery point is updated before a two-phase
+			 * state file reaches disk.  This is a no-op outside recovery as
+			 * the record has been flushed when preparing the transaction.
+			 */
+			XLogFlush(gxact->prepare_end_lsn);
+
 			XlogReadTwoPhaseData(gxact->prepare_start_lsn, &buf, &len);
 			RecreateTwoPhaseFile(gxact->fxid, buf, len);
 			gxact->ondisk = true;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`durable_rename`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errcode_for_file_access`
- 外部函数：`errdetail`
- 外部函数：`errmsg`
- 外部函数：`memcpy`
- 外部函数：`palloc_array`
- 外部函数：`pg_fsync`
- 外部函数：`pgstat_report_wait_end`
- 外部函数：`pgstat_report_wait_start`
- 外部函数：`rename`
- 外部函数：`snprintf`
- 外部函数：`write`
- 大写宏：`COMP_CRC32C`
- 大写宏：`CRC`
- 大写宏：`ENOSPC`
- 大写宏：`ERRCODE_OUT_OF_MEMORY`
- 大写宏：`ERROR`
- 大写宏：`FIN_CRC32C`
- 大写宏：`GXACT`
- 大写宏：`INIT_CRC32C`
- 大写宏：`LSN_FORMAT_ARGS`
- 大写宏：`MAXPGPATH`
- 大写宏：`NULL`
- 大写宏：`O_CREAT`
- 大写宏：`O_TRUNC`
- 大写宏：`O_WRONLY`
- 大写宏：`PG_BINARY`
- 大写宏：`RM_XACT_ID`
- 大写宏：`WAIT_EVENT_TWOPHASE_FILE_SYNC`
- 大写宏：`WAIT_EVENT_TWOPHASE_FILE_WRITE`
- 大写宏：`WAL`
- 大写宏：`XLOG_XACT_OPMASK`
- 大写宏：`XLOG_XACT_PREPARE`
- 大写宏：`XL_ROUTINE`
- 外部类型：`Failed`
- 外部类型：`FullTransactionId`
- 外部类型：`No`
- 外部类型：`Recompute`
- 外部类型：`We`
- 外部类型：`Write`
- 外部类型：`XLogReaderState`
- 外部类型：`XLogRecPtr`
- 外部类型：`XLogRecord`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-fc25c683cb` → 本草稿移入 `cases/defect/auto-postgres-fc25c683cb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
