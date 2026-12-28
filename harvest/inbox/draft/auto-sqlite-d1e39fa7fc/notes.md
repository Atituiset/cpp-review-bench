# auto-sqlite-d1e39fa7fc

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0](https://github.com/sqlite/sqlite/commit/8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-28 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0 (https://github.com/sqlite/sqlite/commit/8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0 Renumber SRT_Discard so that a trigger-step :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3845,20 +3845,22 @@ struct Select {
 **                     each index record in this case.
 */
 #define SRT_Exists       1  /* Store 1 if the result is not empty */
-#define SRT_Discard      2  /* Do not save the results anywhere */
-#define SRT_DistFifo     3  /* Like SRT_Fifo, but unique results only */
-#define SRT_DistQueue    4  /* Like SRT_Queue, but unique results only */
+#define SRT_DistFifo     2  /* Like SRT_Fifo, but unique results only */
+#define SRT_DistQueue    3  /* Like SRT_Queue, but unique results only */
 
 /* The DISTINCT clause is ignored for all of the above.  Not that
 ** IgnorableDistinct() implies IgnorableOrderby() */
 #define IgnorableDistinct(X) ((X->eDest)<=SRT_DistQueue)
 
-#define SRT_Queue        5  /* Store result in an queue */
-#define SRT_Fifo         6  /* Store result as data with an automatic rowid */
+#define SRT_Queue        4  /* Store result in an queue */
+#define SRT_Fifo         5  /* Store result as data with an automatic rowid */
 
 /* The ORDER BY clause is ignored for all of the above */
 #define IgnorableOrderby(X) ((X->eDest)<=SRT_Fifo)
 
+/* The DISTINCT and ORDER BY clauses are honored for SRT_Discard, since
+** they determine which rows are computed when there is a LIMIT. */
+#define SRT_Discard      6  /* Do not save the results anywhere */
 #define SRT_Output       7  /* Output each row of result */
 #define SRT_Mem          8  /* Store result in a memory cell */
 #define SRT_Set          9  /* Store results as keys in an index */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`DISTINCT`
- 大写宏：`ORDER`
- 外部类型：`Do`
- 外部类型：`Like`
- 外部类型：`Not`
- 外部类型：`Output`
- 外部类型：`SRT_Discard`
- 外部类型：`SRT_DistFifo`
- 外部类型：`SRT_DistQueue`
- 外部类型：`SRT_Exists`
- 外部类型：`SRT_Fifo`
- 外部类型：`SRT_Mem`
- 外部类型：`SRT_Output`
- 外部类型：`SRT_Queue`
- 外部类型：`SRT_Set`
- 外部类型：`Store`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d1e39fa7fc` → 本草稿移入 `cases/defect/auto-sqlite-d1e39fa7fc/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
