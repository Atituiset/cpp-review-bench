# auto-linux-e592620f95

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#211c637f587463fc36ceef58dbb5f204ce0317f5](https://github.com/torvalds/linux/commit/211c637f587463fc36ceef58dbb5f204ce0317f5) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #211c637f587463fc36ceef58dbb5f204ce0317f5 (https://github.com/torvalds/linux/commit/211c637f587463fc36ceef58dbb5f204ce0317f5)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 2（原始 PR diff 行 1023；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 211c637f587463fc36ceef58dbb5f204ce0317f5 Merge tag 'drm-next-2027-01-01' of https://gitlab.freedesktop.org/drm/kernel :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1020,12 +1020,20 @@ static void skl_dpll0_update(struct intel_display *display,
 	val = intel_de_read(display, DPLL_CTRL1);
 
 	if (drm_WARN_ON(display->drm,
-			(val & (DPLL_CTRL1_HDMI_MODE(SKL_DPLL0) |
-				DPLL_CTRL1_SSC(SKL_DPLL0) |
-				DPLL_CTRL1_OVERRIDE(SKL_DPLL0))) !=
-			DPLL_CTRL1_OVERRIDE(SKL_DPLL0)))
+			val & (DPLL_CTRL1_HDMI_MODE(SKL_DPLL0) |
+			       DPLL_CTRL1_SSC(SKL_DPLL0))))
 		return;
 
+	/*
+	 * On most (all?) systems DPLL0 gets enabled without
+	 * DPLL_CTRL1_OVERRIDE being set during S3 resume.
+	 * Don't WARN about a DPLL_CTRL1_OVERRIDE mismatch.
+	 */
+	if ((val & DPLL_CTRL1_OVERRIDE(SKL_DPLL0)) == 0) {
+		drm_dbg_kms(display->drm, "DPLL0 override bit not set\n");
+		return;
+	}
+
 	switch (val & DPLL_CTRL1_LINK_RATE_MASK(SKL_DPLL0)) {
 	case DPLL_CTRL1_LINK_RATE(DPLL_CTRL1_LINK_RATE_810, SKL_DPLL0):
 	case DPLL_CTRL1_LINK_RATE(DPLL_CTRL1_LINK_RATE_1350, SKL_DPLL0):
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`drm_WARN_ON`
- 外部函数：`intel_de_read`
- 大写宏：`DPLL_CTRL1`
- 大写宏：`DPLL_CTRL1_HDMI_MODE`
- 大写宏：`DPLL_CTRL1_LINK_RATE`
- 大写宏：`DPLL_CTRL1_LINK_RATE_1350`
- 大写宏：`DPLL_CTRL1_LINK_RATE_810`
- 大写宏：`DPLL_CTRL1_LINK_RATE_MASK`
- 大写宏：`DPLL_CTRL1_OVERRIDE`
- 大写宏：`DPLL_CTRL1_SSC`
- 大写宏：`SKL_DPLL0`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-e592620f95` → 本草稿移入 `cases/defect/auto-linux-e592620f95/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
