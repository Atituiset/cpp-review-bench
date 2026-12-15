# auto-postgres-447b35ef66

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#adf981f7f6be8c23f39a6f04895d86285d0e6d64](https://github.com/postgres/postgres/commit/adf981f7f6be8c23f39a6f04895d86285d0e6d64) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 44 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #adf981f7f6be8c23f39a6f04895d86285d0e6d64 (https://github.com/postgres/postgres/commit/adf981f7f6be8c23f39a6f04895d86285d0e6d64)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 1765；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT adf981f7f6be8c23f39a6f04895d86285d0e6d64 Fix incremental backup with --with-segsize greater than 4 GB :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1762,7 +1762,7 @@ sendFile(bbsink *sink, const char *readfilename, const char *tarfilename,
 			 */
 			relative_blkno = incremental_blocks[ibindex++];
 			cnt = read_file_data_into_buffer(sink, readfilename, fd,
-											 relative_blkno * BLCKSZ,
+											 (off_t) relative_blkno * BLCKSZ,
 											 BLCKSZ,
 											 relative_blkno + segno * RELSEG_SIZE,
 											 verify_checksum,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`ereport`
- 外部函数：`errmsg`
- 外部函数：`pg_checksum_page`
- 外部函数：`pg_pread`
- 外部函数：`pgstat_report_wait_end`
- 外部函数：`pgstat_report_wait_start`
- 外部函数：`processed`
- 大写宏：`BLCKSZ`
- 大写宏：`INJECTION_POINT_CACHED`
- 大写宏：`IS_INJECTION_POINT_ATTACHED`
- 大写宏：`LSN`
- 大写宏：`NULL`
- 大写宏：`RELSEG_SIZE`
- 大写宏：`SIMULAT`
- 大写宏：`USE_INJECTION_POINTS`
- 大写宏：`WAIT_EVENT_BASEBACKUP_READ`
- 大写宏：`WAL`
- 大写宏：`WARNING`
- 外部类型：`BlockNumber`
- 外部类型：`Handle`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`Make`
- 外部类型：`Only`
- 外部类型：`Otherwise`
- 外部类型：`Page`
- 外部类型：`PageHeader`
- 外部类型：`Perform`
- 外部类型：`Retry`
- 外部类型：`Retrying`
- 外部类型：`See`
- 外部类型：`Since`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`Verify`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`XLogRecPtr`
- 外部类型：`off_t`
- 外部类型：`size_t`
- 外部类型：`ssize_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-447b35ef66` → 本草稿移入 `cases/defect/auto-postgres-447b35ef66/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
