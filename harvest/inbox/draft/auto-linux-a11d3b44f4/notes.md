# auto-linux-a11d3b44f4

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
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b83b037f934ea2bca81cc159e11e6814bb435ac7 (https://github.com/torvalds/linux/commit/b83b037f934ea2bca81cc159e11e6814bb435ac7)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 328；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b83b037f934ea2bca81cc159e11e6814bb435ac7 Merge branch 'ternary-nospec' :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -322,17 +322,15 @@ static const struct file_operations eventfd_fops = {
  */
 struct file *eventfd_fget(int fd)
 {
+	CLASS(fd, f)(fd);
 	struct file *file;
 
-	file = fget(fd);
-	if (!file)
+	if (fd_empty(f))
 		return ERR_PTR(-EBADF);
-	if (file->f_op != &eventfd_fops) {
-		fput(file);
+	file = verify_file(fd_file(f), &eventfd_fops);
+	if (!file)
 		return ERR_PTR(-EINVAL);
-	}
-
-	return file;
+	return get_file(file);
 }
 EXPORT_SYMBOL_GPL(eventfd_fget);
 
@@ -367,7 +365,8 @@ struct eventfd_ctx *eventfd_ctx_fileget(struct file *file)
 {
 	struct eventfd_ctx *ctx;
 
-	if (file->f_op != &eventfd_fops)
+	file = verify_file(file, &eventfd_fops);
+	if (!file)
 		return ERR_PTR(-EINVAL);
 
 	ctx = file->private_data;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`eventfd_signal`
- 外部函数：`fget`
- 外部函数：`fput`
- 外部函数：`read`
- 外部函数：`write`
- 大写宏：`EBADF`
- 大写宏：`EFD_SEMAPHORE`
- 大写宏：`EINVAL`
- 大写宏：`ERR_PTR`
- 大写宏：`EXPORT_SYMBOL_GPL`
- 外部类型：`Every`
- 外部类型：`If`
- 外部类型：`The`
- 外部类型：`file`
- 外部类型：`kref`
- 外部类型：`wait_queue_head_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-a11d3b44f4` → 本草稿移入 `cases/defect/auto-linux-a11d3b44f4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
