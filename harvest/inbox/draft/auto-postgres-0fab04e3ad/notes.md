# auto-postgres-0fab04e3ad

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b194e239b3746d7902f12193f93f7c763ae322b6](https://github.com/postgres/postgres/commit/b194e239b3746d7902f12193f93f7c763ae322b6) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b194e239b3746d7902f12193f93f7c763ae322b6 (https://github.com/postgres/postgres/commit/b194e239b3746d7902f12193f93f7c763ae322b6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 903；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b194e239b3746d7902f12193f93f7c763ae322b6 Rename READ_STREAM_SEQUENTIAL to READ_STREAM_NO_ADVICE. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -895,12 +895,12 @@ read_stream_begin_impl(int flags,
 	/*
 	 * Read-ahead advice simulating asynchronous I/O with synchronous calls.
 	 * Issue advice only if AIO is not used, direct I/O isn't enabled, the
-	 * caller hasn't promised sequential access (overriding our detection
-	 * heuristics), and max_ios hasn't been set to zero.
+	 * caller hasn't passed READ_STREAM_NO_ADVICE, and max_ios hasn't been set
+	 * to zero.
 	 */
 	if (stream->sync_mode &&
 		(io_direct_flags & IO_DIRECT_DATA) == 0 &&
-		(flags & READ_STREAM_SEQUENTIAL) == 0 &&
+		(flags & READ_STREAM_NO_ADVICE) == 0 &&
 		max_ios > 0)
 		stream->advice_enabled = true;
 #endif
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`access`
- 大写宏：`AIO`
- 大写宏：`IO_DIRECT_DATA`
- 大写宏：`READ_STREAM_SEQUENTIAL`
- 外部类型：`Issue`
- 外部类型：`Read`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-0fab04e3ad` → 本草稿移入 `cases/defect/auto-postgres-0fab04e3ad/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
