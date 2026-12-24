# auto-linux-3315ac7a82

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#19ccdec18fd37b0d8444f1eccf231f2e344450a2](https://github.com/torvalds/linux/commit/19ccdec18fd37b0d8444f1eccf231f2e344450a2) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 43 |
| 编译错误数（gcc syntax-only） | 74（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #19ccdec18fd37b0d8444f1eccf231f2e344450a2 (https://github.com/torvalds/linux/commit/19ccdec18fd37b0d8444f1eccf231f2e344450a2)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 375；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 19ccdec18fd37b0d8444f1eccf231f2e344450a2 Merge tag 'for-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/sre/linux-power-supply :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -357,33 +357,23 @@ static int at91_shdwc_probe(struct platform_device *pdev)
 	match = of_match_node(at91_shdwc_of_match, pdev->dev.of_node);
 	at91_shdwc->rcfg = match->data;
 
-	at91_shdwc->sclk = devm_clk_get(&pdev->dev, NULL);
+	at91_shdwc->sclk = devm_clk_get_enabled(&pdev->dev, NULL);
 	if (IS_ERR(at91_shdwc->sclk))
 		return PTR_ERR(at91_shdwc->sclk);
 
-	ret = clk_prepare_enable(at91_shdwc->sclk);
-	if (ret) {
-		dev_err(&pdev->dev, "Could not enable slow clock\n");
-		return ret;
-	}
-
 	at91_wakeup_status(pdev);
 
 	at91_shdwc_dt_configure(pdev);
 
 	np = of_find_matching_node(NULL, at91_pmc_ids);
-	if (!np) {
-		ret = -ENODEV;
-		goto clk_disable;
-	}
+	if (!np)
+		return -ENODEV;
 
 	at91_shdwc->pmc_base = of_iomap(np, 0);
 	of_node_put(np);
 
-	if (!at91_shdwc->pmc_base) {
-		ret = -ENOMEM;
-		goto clk_disable;
-	}
+	if (!at91_shdwc->pmc_base)
+		return -ENOMEM;
 
 	if (at91_shdwc->rcfg->ddrc.type_mask) {
 		np = of_find_compatible_node(NULL, NULL,
@@ -417,9 +407,6 @@ static int at91_shdwc_probe(struct platform_device *pdev)
 
 unmap:
 	iounmap(at91_shdwc->pmc_base);
-clk_disable:
-	clk_disable_unprepare(at91_shdwc->sclk);
-
 	return ret;
 }
 
@@ -437,8 +424,6 @@ static void at91_shdwc_remove(struct platform_device *pdev)
 	if (shdw->mpddrc_base)
 		iounmap(shdw->mpddrc_base);
 	iounmap(shdw->pmc_base);
-
-	clk_disable_unprepare(shdw->sclk);
 }
 
 static struct platform_driver at91_shdwc_driver = {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`clk_disable_unprepare`
- 外部函数：`clk_prepare_enable`
- 外部函数：`dev_dbg`
- 外部函数：`dev_err`
- 外部函数：`dev_info`
- 外部函数：`dev_warn`
- 外部函数：`devm_clk_get`
- 外部函数：`iounmap`
- 外部函数：`of_find_compatible_node`
- 外部函数：`of_find_matching_node`
- 外部函数：`of_iomap`
- 外部函数：`of_match_node`
- 外部函数：`of_node_put`
- 外部函数：`of_property_read_bool`
- 外部函数：`of_property_read_u32`
- 外部函数：`platform_get_drvdata`
- 外部函数：`readl`
- 外部函数：`writel`
- 大写宏：`ARRAY_SIZE`
- 大写宏：`DIV_ROUND_UP_ULL`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`GENMASK`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`RTC`
- 大写宏：`RTT`
- 大写宏：`WKUP`
- 外部类型：`Could`
- 外部类型：`Down`
- 外部类型：`Inputs`
- 外部类型：`Mode`
- 外部类型：`Register`
- 外部类型：`Shut`
- 外部类型：`Shutdown`
- 外部类型：`Simple`
- 外部类型：`Status`
- 外部类型：`Up`
- 外部类型：`Wake`
- 外部类型：`clk`
- 外部类型：`device_node`
- 外部类型：`platform_device`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-3315ac7a82` → 本草稿移入 `cases/defect/auto-linux-3315ac7a82/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
