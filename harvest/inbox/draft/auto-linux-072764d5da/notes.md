# auto-linux-072764d5da

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#55b53566aca7ffffa2b0447ffc02e6b1dabca634](https://github.com/torvalds/linux/commit/55b53566aca7ffffa2b0447ffc02e6b1dabca634) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #55b53566aca7ffffa2b0447ffc02e6b1dabca634 (https://github.com/torvalds/linux/commit/55b53566aca7ffffa2b0447ffc02e6b1dabca634)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 55b53566aca7ffffa2b0447ffc02e6b1dabca634 Merge tag 'x86-urgent-2026-12-06' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -872,6 +872,39 @@ static __always_inline bool vc_from_invalid_context(struct pt_regs *regs)
 	return is_vc2_stack(sp) && !is_vc2_stack(prev_sp);
 }
 
+static bool vc_handle_no_ghcb(struct pt_regs *regs, unsigned long exit_code)
+{
+	struct es_em_ctxt ctxt;
+	long *reg;
+
+	/* Without a GHCB, only DR7 accesses are currently handled */
+	if (exit_code != SVM_EXIT_READ_DR7 && exit_code != SVM_EXIT_WRITE_DR7)
+		goto fail;
+
+	if (sev_status & MSR_AMD64_SNP_DEBUG_SWAP)
+		goto fail;
+
+	if (vc_init_em_ctxt(&ctxt, regs, exit_code) != ES_OK)
+		goto fail;
+
+	if (vc_check_opcode_bytes(&ctxt, exit_code) != ES_OK)
+		goto fail;
+
+	reg = vc_insn_get_rm(&ctxt);
+	if (!reg)
+		goto fail;
+
+	if (exit_code == SVM_EXIT_READ_DR7)
+		*reg = DR7_RESET_VALUE;
+
+	vc_finish_insn(&ctxt);
+
+	return true;
+
+fail:
+	sev_es_terminate(SEV_TERM_SET_LINUX, GHCB_TERM_VC_NO_GHCB);
+}
+
 static bool vc_raw_handle_exception(struct pt_regs *regs, unsigned long error_code)
 {
 	struct ghcb_state state;
@@ -881,6 +914,8 @@ static bool vc_raw_handle_exception(struct pt_regs *regs, unsigned long error_co
 	bool ret = true;
 
 	ghcb = __sev_get_ghcb(&state);
+	if (!ghcb)
+		return vc_handle_no_ghcb(regs, error_code);
 
 	vc_ghcb_invalidate(ghcb);
 	result = vc_init_em_ctxt(&ctxt, regs, error_code);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__sev_get_ghcb`
- 外部函数：`__this_cpu_ist_bottom_va`
- 外部函数：`__this_cpu_ist_top_va`
- 外部函数：`vc_ghcb_invalidate`
- 外部函数：`vc_init_em_ctxt`
- 大写宏：`VC2`
- 外部类型：`ghcb_state`
- 外部类型：`pt_regs`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-072764d5da` → 本草稿移入 `cases/defect/auto-linux-072764d5da/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
