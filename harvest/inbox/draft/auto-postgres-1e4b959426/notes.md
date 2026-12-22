# auto-postgres-1e4b959426

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#7bb27b2d53544b97265c7f80a0d5695783c99756](https://github.com/postgres/postgres/commit/7bb27b2d53544b97265c7f80a0d5695783c99756) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7bb27b2d53544b97265c7f80a0d5695783c99756 (https://github.com/postgres/postgres/commit/7bb27b2d53544b97265c7f80a0d5695783c99756)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 988；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7bb27b2d53544b97265c7f80a0d5695783c99756 Flush WAL before truncating pg_commit_ts :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -859,8 +859,6 @@ ExtendCommitTs(TransactionId newestXact)
 /*
  * Remove all CommitTs segments before the one holding the passed
  * transaction ID.
- *
- * Note that we don't need to flush XLOG here.
  */
 void
 TruncateCommitTs(TransactionId oldestXact)
@@ -878,7 +876,7 @@ TruncateCommitTs(TransactionId oldestXact)
 						   &cutoffPage))
 		return;					/* nothing to remove */
 
-	/* Write XLOG record */
+	/* Write and flush XLOG record */
 	WriteTruncateXlogRec(cutoffPage, oldestXact);
 
 	/* Now we can remove the old CommitTs segment(s) */
@@ -973,19 +971,21 @@ commit_ts_errdetail_for_io_error(const void *opaque_data)
 }
 
 /*
- * Write a TRUNCATE xlog record
+ * Write and flush a TRUNCATE xlog record
  */
 static void
 WriteTruncateXlogRec(int64 pageno, TransactionId oldestXid)
 {
+	XLogRecPtr	recptr;
 	xl_commit_ts_truncate xlrec;
 
 	xlrec.pageno = pageno;
 	xlrec.oldestXid = oldestXid;
 
 	XLogBeginInsert();
 	XLogRegisterData(&xlrec, SizeOfCommitTsTruncate);
-	(void) XLogInsert(RM_COMMIT_TS_ID, COMMIT_TS_TRUNCATE);
+	recptr = XLogInsert(RM_COMMIT_TS_ID, COMMIT_TS_TRUNCATE);
+	XLogFlush(recptr);
 }
 
 /*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`segment`
- 大写宏：`BLCKSZ`
- 大写宏：`COMMIT_TS_TRUNCATE`
- 大写宏：`RM_COMMIT_TS_ID`
- 大写宏：`TRUNCATE`
- 大写宏：`XLOG`
- 外部类型：`Check`
- 外部类型：`CommitTimestampEntry`
- 外部类型：`CommitTs`
- 外部类型：`CommitTsCtl`
- 外部类型：`CommitTsSlruDesc`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`Remove`
- 外部类型：`ReplOriginId`
- 外部类型：`SimpleLruTruncate`
- 外部类型：`SizeOfCommitTimestampEntry`
- 外部类型：`SizeOfCommitTsTruncate`
- 外部类型：`SlruScanDirCbReportPresence`
- 外部类型：`The`
- 外部类型：`TimestampTz`
- 外部类型：`TransactionId`
- 外部类型：`We`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-1e4b959426` → 本草稿移入 `cases/defect/auto-postgres-1e4b959426/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
