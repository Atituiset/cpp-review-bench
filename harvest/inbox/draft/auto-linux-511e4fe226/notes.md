# auto-linux-511e4fe226

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#aa4de5963c8e3f956affefdc161aefe19f943659](https://github.com/torvalds/linux/commit/aa4de5963c8e3f956affefdc161aefe19f943659) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #aa4de5963c8e3f956affefdc161aefe19f943659 (https://github.com/torvalds/linux/commit/aa4de5963c8e3f956affefdc161aefe19f943659)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT aa4de5963c8e3f956affefdc161aefe19f943659 fs: don't speculate past fd type checks :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -13,6 +13,7 @@
 #include <linux/cleanup.h>
 #include <linux/err.h>
 #include <linux/vfsdebug.h>
+#include <linux/nospec.h>
 
 struct file;
 
@@ -85,6 +86,18 @@ DEFINE_CLASS(fd, struct fd, fdput(_T), fdget(fd), int fd)
 DEFINE_CLASS(fd_raw, struct fd, fdput(_T), fdget_raw(fd), int fd)
 DEFINE_CLASS(fd_pos, struct fd, fdput_pos(_T), fdget_pos(fd), int fd)
 
+/*
+ * verify_file - @file if its file operations are @fops, NULL otherwise
+ *
+ * The check is a data dependency, not a branch, so the result is NULL
+ * even when the CPU speculates. Use it as 'file = verify_file(file, ops)'
+ * and only use the returned pointer afterwards: testing the result is
+ * fine, testing it and then using the original @file is not.
+ */
+#define verify_file(file, fops) ({					\
+	typeof(file) __vf_file = (file);				\
+	ternary_nospec_eq(__vf_file->f_op, fops, __vf_file, NULL); })
+
 extern int f_dupfd(unsigned int from, struct file *file, unsigned flags);
 extern int replace_fd(unsigned fd, struct file *file, unsigned flags);
 extern void set_close_on_exec(unsigned int fd, int flag);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__f_unlock_pos`
- 外部函数：`f_dupfd`
- 外部函数：`fdget_pos`
- 外部函数：`fdget_raw`
- 外部函数：`fdput`
- 外部函数：`fput`
- 外部函数：`replace_fd`
- 外部函数：`set_close_on_exec`
- 外部函数：`unlikely`
- 大写宏：`DEFINE_CLASS`
- 外部类型：`fd`
- 外部类型：`file`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-511e4fe226` → 本草稿移入 `cases/defect/auto-linux-511e4fe226/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
