# auto-linux-071686956f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#d36794e015336c3d3a3778e05a34d58dc3a0ebf6](https://github.com/torvalds/linux/commit/d36794e015336c3d3a3778e05a34d58dc3a0ebf6) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 4 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d36794e015336c3d3a3778e05a34d58dc3a0ebf6 (https://github.com/torvalds/linux/commit/d36794e015336c3d3a3778e05a34d58dc3a0ebf6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 10（原始 PR diff 行 37；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d36794e015336c3d3a3778e05a34d58dc3a0ebf6 nospec: hide the resulting array index mask from the compiler too :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -28,13 +28,19 @@ struct task_struct;
 static inline unsigned long array_index_mask_nospec(unsigned long index,
 						    unsigned long size)
 {
+	unsigned long mask;
+
 	/*
 	 * Always calculate and emit the mask even if the compiler
 	 * thinks the mask is not needed. The compiler does not take
 	 * into account the value of @index under speculation.
 	 */
 	OPTIMIZER_HIDE_VAR(index);
-	return ~(long)(index | (size - 1UL - index)) >> (BITS_PER_LONG - 1);
+	mask = ~(long)(index | (size - 1UL - index)) >> (BITS_PER_LONG - 1);
+
+	/* Knowing it's 0 or ~0, the compiler could turn uses into branches */
+	OPTIMIZER_HIDE_VAR(mask);
+	return mask;
 }
 #endif
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`BITS_PER_LONG`
- 大写宏：`OPTIMIZER_HIDE_VAR`
- 外部类型：`Always`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-071686956f` → 本草稿移入 `cases/defect/auto-linux-071686956f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
