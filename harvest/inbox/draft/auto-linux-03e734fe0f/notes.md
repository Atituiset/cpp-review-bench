# auto-linux-03e734fe0f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#92d0bdc2a407ff027f88b164da9cfff971310b88](https://github.com/torvalds/linux/commit/92d0bdc2a407ff027f88b164da9cfff971310b88) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #92d0bdc2a407ff027f88b164da9cfff971310b88 (https://github.com/torvalds/linux/commit/92d0bdc2a407ff027f88b164da9cfff971310b88)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 129；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 92d0bdc2a407ff027f88b164da9cfff971310b88 Merge tag 'timers-core-2026-12-23' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -114,19 +114,37 @@ struct posix_clock_context {
 };
 
 /**
- * posix_clock_register() - register a new clock
- * @clk:   Pointer to the clock. Caller must provide 'ops' field
- * @dev:   Pointer to the initialized device. Caller must provide
- *         'release' field
+ * posix_clock_register_subclass() - register a new clock with a lockdep subclass
+ * @clk:      Pointer to the clock. Caller must provide 'ops' field
+ * @dev:      Pointer to the initialized device. Caller must provide
+ *            'release' field
+ * @subclass: Lockdep subclass for @clk->rwsem (0 for default)
  *
  * A clock driver calls this function to register itself with the
  * clock device subsystem. If 'clk' points to dynamically allocated
  * memory, then the caller must provide a 'release' function to free
  * that memory.
  *
- * Returns zero on success, non-zero otherwise.
+ * Return: 0 on success, negative error code otherwise.
+ */
+int posix_clock_register_subclass(struct posix_clock *clk, struct device *dev,
+				  unsigned int subclass);
+
+/**
+ * posix_clock_register() - register a new clock
+ * @clk:   Pointer to the clock. Caller must provide 'ops' field
+ * @dev:   Pointer to the initialized device. Caller must provide
+ *         'release' field
+ *
+ * Wrapper around posix_clock_register_subclass() using the default lockdep
+ * subclass.
+ *
+ * Return: 0 on success, negative error code otherwise.
  */
-int posix_clock_register(struct posix_clock *clk, struct device *dev);
+static inline int posix_clock_register(struct posix_clock *clk, struct device *dev)
+{
+	return posix_clock_register_subclass(clk, dev, 0);
+}
 
 /**
  * posix_clock_unregister() - unregister a clock
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__poll_t`
- 外部函数：`int`
- 外部函数：`long`
- 外部函数：`posix_clock_register`
- 外部函数：`posix_clock_unregister`
- 外部函数：`ssize_t`
- 外部类型：`Caller`
- 外部类型：`If`
- 外部类型：`Optional`
- 外部类型：`Pointer`
- 外部类型：`Returns`
- 外部类型：`__kernel_timex`
- 外部类型：`cdev`
- 外部类型：`device`
- 外部类型：`file`
- 外部类型：`fmode_t`
- 外部类型：`module`
- 外部类型：`rw_semaphore`
- 外部类型：`size_t`
- 外部类型：`timespec64`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-03e734fe0f` → 本草稿移入 `cases/defect/auto-linux-03e734fe0f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
