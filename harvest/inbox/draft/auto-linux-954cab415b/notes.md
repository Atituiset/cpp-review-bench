# auto-linux-954cab415b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#bb8d40b86d3f662f4ada53fcc36853d0f879821a](https://github.com/torvalds/linux/commit/bb8d40b86d3f662f4ada53fcc36853d0f879821a) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 376 |
| 编译错误数（gcc syntax-only） | 47（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bb8d40b86d3f662f4ada53fcc36853d0f879821a (https://github.com/torvalds/linux/commit/bb8d40b86d3f662f4ada53fcc36853d0f879821a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bb8d40b86d3f662f4ada53fcc36853d0f879821a Merge tag 'sched-urgent-2026-12-06' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1934,6 +1934,7 @@ extern void dl_bw_free(int cpu, u64 dl_bw);
 
 /* set_cpus_allowed_force() - consider using set_cpus_allowed_ptr() instead */
 extern void set_cpus_allowed_force(struct task_struct *p, const struct cpumask *new_mask);
+extern void __set_cpus_allowed_force(struct task_struct *p, const struct cpumask *new_mask);
 
 /**
  * set_cpus_allowed_ptr - set CPU affinity mask of a task
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`active`
- 外部函数：`entities`
- 外部函数：`instances`
- 外部函数：`is`
- 外部函数：`sched_setattr`
- 大写宏：`CONFIG_FAIR_GROUP_SCHED`
- 大写宏：`CONFIG_RT_GROUP_SCHED`
- 大写宏：`CONFIG_SCHEDSTATS`
- 大写宏：`CONFIG_SCHED_CORE`
- 大写宏：`CPU`
- 外部类型：`Absolute`
- 外部类型：`Actual`
- 外部类型：`Allows`
- 外部类型：`Approximated`
- 外部类型：`Copied`
- 外部类型：`For`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Initialized`
- 外部类型：`Maximum`
- 外部类型：`Note`
- 外部类型：`Only`
- 外部类型：`Original`
- 外部类型：`Per`
- 外部类型：`Protected`
- 外部类型：`Put`
- 外部类型：`Relative`
- 外部类型：`Remaining`
- 外部类型：`Separation`
- 外部类型：`Some`
- 外部类型：`Specifying`
- 外部类型：`This`
- 外部类型：`cfs_rq`
- 外部类型：`list_head`
- 外部类型：`rb_node`
- 外部类型：`rt_rq`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-954cab415b` → 本草稿移入 `cases/defect/auto-linux-954cab415b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
