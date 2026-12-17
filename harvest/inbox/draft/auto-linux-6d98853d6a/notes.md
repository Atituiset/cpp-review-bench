# auto-linux-6d98853d6a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#db76e4b3b62c3466ba829ce49da26324be6ae1f2](https://github.com/torvalds/linux/commit/db76e4b3b62c3466ba829ce49da26324be6ae1f2) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #db76e4b3b62c3466ba829ce49da26324be6ae1f2 (https://github.com/torvalds/linux/commit/db76e4b3b62c3466ba829ce49da26324be6ae1f2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 9551；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT db76e4b3b62c3466ba829ce49da26324be6ae1f2 Merge tag 'bpf-fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/bpf/bpf :: PR 修复动作推断：修复前缓冲区溢出（加长度约束）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -9418,7 +9418,7 @@ static void btf_vmlinux_inline_lazy_init(void)
 		pr_warn("invalid vmlinux inline BTF link\n");
 		return;
 	}
-	vmlinux_inline_attr = sysfs_btf_add("vmlinux.inline", NULL,
+	vmlinux_inline_attr = sysfs_btf_add("vmlinux.extra", NULL,
 					    vmlinux_inline_link->btf_size, true,
 					    vmlinux_inline_link->module_name);
 	if (IS_ERR(vmlinux_inline_attr)) {
@@ -9546,9 +9546,9 @@ static int btf_module_notify(struct notifier_block *nb, unsigned long op,
 		btf_mod->sysfs_attr = attr;
 
 		if (relocated_inline_data) {
-			char name[MODULE_NAME_LEN + sizeof(".inline")];
+			char name[MODULE_NAME_LEN + sizeof(".extra")];
 
-			snprintf(name, sizeof(name), "%s.inline", mod->name);
+			snprintf(name, sizeof(name), "%s.extra", mod->name);
 			attr = sysfs_btf_add(name, relocated_inline_data,
 					     inline_data_size, false, NULL);
 			if (IS_ERR(attr)) {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`pr_warn`
- 外部函数：`snprintf`
- 外部函数：`sysfs_btf_add`
- 大写宏：`BTF`
- 大写宏：`IS_ERR`
- 大写宏：`MODULE_NAME_LEN`
- 大写宏：`NULL`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-6d98853d6a` → 本草稿移入 `cases/defect/auto-linux-6d98853d6a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
