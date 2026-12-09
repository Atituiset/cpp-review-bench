# auto-linux-8d8c12e0e2

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#13de73abd1005327054d7f574099a7af6e52f7e6](https://github.com/torvalds/linux/commit/13de73abd1005327054d7f574099a7af6e52f7e6) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 13 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #13de73abd1005327054d7f574099a7af6e52f7e6 (https://github.com/torvalds/linux/commit/13de73abd1005327054d7f574099a7af6e52f7e6)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1947；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 13de73abd1005327054d7f574099a7af6e52f7e6 fsnotify: don't speculate past inotify/fanotify fd type checks :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1865,6 +1865,7 @@ static int do_fanotify_mark(int fanotify_fd, unsigned int flags, __u64 mask,
 {
 	struct inode *inode = NULL;
 	struct fsnotify_group *group;
+	struct file *file;
 	struct path path;
 	struct fan_fsid __fsid, *fsid = NULL;
 	struct user_namespace *user_ns = NULL;
@@ -1944,9 +1945,10 @@ static int do_fanotify_mark(int fanotify_fd, unsigned int flags, __u64 mask,
 		return -EBADF;
 
 	/* verify that this is indeed an fanotify instance */
-	if (unlikely(fd_file(f)->f_op != &fanotify_fops))
+	file = verify_file(fd_file(f), &fanotify_fops);
+	if (unlikely(!file))
 		return -EINVAL;
-	group = fd_file(f)->private_data;
+	group = file->private_data;
 
 	/* Only report mount events on mnt namespace */
 	if (FAN_GROUP_FLAG(group, FAN_REPORT_MNT)) {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fd_file`
- 外部函数：`unlikely`
- 大写宏：`EBADF`
- 大写宏：`EINVAL`
- 大写宏：`FAN_GROUP_FLAG`
- 大写宏：`FAN_REPORT_MNT`
- 大写宏：`NULL`
- 外部类型：`Only`
- 外部类型：`__kernel_fsid_t`
- 外部类型：`fsnotify_group`
- 外部类型：`inode`
- 外部类型：`path`
- 外部类型：`super_block`
- 外部类型：`user_namespace`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-8d8c12e0e2` → 本草稿移入 `cases/defect/auto-linux-8d8c12e0e2/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
