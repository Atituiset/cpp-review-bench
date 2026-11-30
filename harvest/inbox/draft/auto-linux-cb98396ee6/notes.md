# auto-linux-cb98396ee6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#2b51da20dc62934a4add515a59043002f2d31d96](https://github.com/torvalds/linux/commit/2b51da20dc62934a4add515a59043002f2d31d96) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2b51da20dc62934a4add515a59043002f2d31d96 (https://github.com/torvalds/linux/commit/2b51da20dc62934a4add515a59043002f2d31d96)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 3808；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2b51da20dc62934a4add515a59043002f2d31d96 Merge tag 'x86-urgent-2026-11-29' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3787,42 +3787,3 @@ void __warn_thunk(void)
 {
 	WARN_ONCE(1, "Unpatched return thunk in use. This should not happen!\n");
 }
-
-#ifdef CONFIG_MITIGATION_SRSO
-/*
- * Called during exception/interrupt entry if interrupted during the
- * safe-RET sequence.  The safe-RET sequence consists of 3 instructions:
- *
- *	CALL
- *	LEA 8(%RSP), %RSP
- *	RET
- *
- * An interrupt after the CALL or after the LEA could potentially lead
- * to branch predictor poisoning and results in the sequence not being
- * able to be safely resumed.
- *
- * Therefore, modify the regs state as if the remaining part of the
- * safe-RET sequence executed so the interrupt returns back to the
- * desired return target, instead of the to the safe-RET sequence.
- */
-void noinstr handle_interrupted_saferet(struct pt_regs *regs)
-{
-	unsigned long rip = regs->ip;
-
-	if (rip == (unsigned long) srso_safe_ret ||
-	    rip == (unsigned long) srso_alias_safe_ret) {
-	    /* Modify stack pointer as if LEA executed: */
-	    regs->sp += 8;
-	}
-
-	/*
-	 * Adjust registers as if RET executed:
-	 *
-	 * 1. Read the return address off the stack and into rIP:
-	 */
-	regs->ip = *(unsigned long *)(regs->sp);
-
-	/* 2. Pop rIP off the stack: */
-	regs->sp += 8;
-}
-#endif /* CONFIG_MITIGATION_SRSO */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`CALL`
- 大写宏：`CONFIG_MITIGATION_SRSO`
- 大写宏：`LEA`
- 大写宏：`RET`
- 大写宏：`RSP`
- 大写宏：`WARN_ONCE`
- 外部类型：`Adjust`
- 外部类型：`An`
- 外部类型：`Called`
- 外部类型：`Modify`
- 外部类型：`Pop`
- 外部类型：`Read`
- 外部类型：`The`
- 外部类型：`Therefore`
- 外部类型：`This`
- 外部类型：`Unpatched`
- 外部类型：`pt_regs`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-cb98396ee6` → 本草稿移入 `cases/defect/auto-linux-cb98396ee6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
