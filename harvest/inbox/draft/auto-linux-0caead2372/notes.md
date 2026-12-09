# auto-linux-0caead2372

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#b83b037f934ea2bca81cc159e11e6814bb435ac7](https://github.com/torvalds/linux/commit/b83b037f934ea2bca81cc159e11e6814bb435ac7) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 4 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b83b037f934ea2bca81cc159e11e6814bb435ac7 (https://github.com/torvalds/linux/commit/b83b037f934ea2bca81cc159e11e6814bb435ac7)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b83b037f934ea2bca81cc159e11e6814bb435ac7 Merge branch 'ternary-nospec' :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -44,6 +44,34 @@
 			:"cc");			\
 	__mask; })
 
+#ifdef CONFIG_X86_CMOV
+/* See ternary_nospec() */
+static __always_inline unsigned long __ternary_nospec(unsigned long cond,
+		unsigned long a, unsigned long b)
+{
+	asm("test %[cond],%[cond]\n\t"
+	    "cmovne %[a],%[b]"
+	    : [b] "+r" (b)
+	    : [cond] "r" (cond), [a] ASM_INPUT_RM (a)
+	    : "cc");
+	return b;
+}
+#define __ternary_nospec __ternary_nospec
+
+/* See ternary_nospec_eq() */
+static __always_inline unsigned long __ternary_nospec_eq(unsigned long x,
+		unsigned long y, unsigned long eq, unsigned long ne)
+{
+	asm("cmp %[y],%[x]\n\t"
+	    "cmove %[eq],%[ne]"
+	    : [ne] "+r" (ne)
+	    : [x] "r" (x), [y] "re" (y), [eq] ASM_INPUT_RM (eq)
+	    : "cc");
+	return ne;
+}
+#define __ternary_nospec_eq __ternary_nospec_eq
+#endif
+
 /* Prevent speculative execution past this barrier. */
 #define barrier_nospec() alternative("", "lfence", X86_FEATURE_LFENCE_RDTSC)
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`alternative`
- 外部函数：`barrier_nospec`
- 大写宏：`X86_FEATURE_LFENCE_RDTSC`
- 外部类型：`Prevent`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-0caead2372` → 本草稿移入 `cases/defect/auto-linux-0caead2372/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
