# auto-linux-8aef6f0cb4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#19ccdec18fd37b0d8444f1eccf231f2e344450a2](https://github.com/torvalds/linux/commit/19ccdec18fd37b0d8444f1eccf231f2e344450a2) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 47 |
| 编译错误数（gcc syntax-only） | 15（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #19ccdec18fd37b0d8444f1eccf231f2e344450a2 (https://github.com/torvalds/linux/commit/19ccdec18fd37b0d8444f1eccf231f2e344450a2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 156；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 19ccdec18fd37b0d8444f1eccf231f2e344450a2 Merge tag 'for-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/sre/linux-power-supply :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -153,22 +153,15 @@ static int at91_poweroff_probe(struct platform_device *pdev)
 {
 	struct device_node *np;
 	u32 ddr_type;
-	int ret;
 
 	at91_shdwc.shdwc_base = devm_platform_ioremap_resource(pdev, 0);
 	if (IS_ERR(at91_shdwc.shdwc_base))
 		return PTR_ERR(at91_shdwc.shdwc_base);
 
-	at91_shdwc.sclk = devm_clk_get(&pdev->dev, NULL);
+	at91_shdwc.sclk = devm_clk_get_enabled(&pdev->dev, NULL);
 	if (IS_ERR(at91_shdwc.sclk))
 		return PTR_ERR(at91_shdwc.sclk);
 
-	ret = clk_prepare_enable(at91_shdwc.sclk);
-	if (ret) {
-		dev_err(&pdev->dev, "Could not enable slow clock\n");
-		return ret;
-	}
-
 	at91_wakeup_status(pdev);
 
 	if (pdev->dev.of_node)
@@ -179,10 +172,8 @@ static int at91_poweroff_probe(struct platform_device *pdev)
 		at91_shdwc.mpddrc_base = of_iomap(np, 0);
 		of_node_put(np);
 
-		if (!at91_shdwc.mpddrc_base) {
-			ret = -ENOMEM;
-			goto clk_disable;
-		}
+		if (!at91_shdwc.mpddrc_base)
+			return -ENOMEM;
 
 		ddr_type = readl(at91_shdwc.mpddrc_base + AT91_DDRSDRC_MDR) &
 				 AT91_DDRSDRC_MD;
@@ -196,10 +187,6 @@ static int at91_poweroff_probe(struct platform_device *pdev)
 	pm_power_off = at91_poweroff;
 
 	return 0;
-
-clk_disable:
-	clk_disable_unprepare(at91_shdwc.sclk);
-	return ret;
 }
 
 static void at91_poweroff_remove(struct platform_device *pdev)
@@ -209,8 +196,6 @@ static void at91_poweroff_remove(struct platform_device *pdev)
 
 	if (at91_shdwc.mpddrc_base)
 		iounmap(at91_shdwc.mpddrc_base);
-
-	clk_disable_unprepare(at91_shdwc.sclk);
 }
 
 static const struct of_device_id at91_poweroff_of_match[] = {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__stringify`
- 外部函数：`clk_disable_unprepare`
- 外部函数：`clk_prepare_enable`
- 外部函数：`cpu_to_le32`
- 外部函数：`dev_err`
- 外部函数：`dev_info`
- 外部函数：`devm_clk_get`
- 外部函数：`devm_platform_ioremap_resource`
- 外部函数：`iounmap`
- 外部函数：`of_iomap`
- 外部函数：`of_node_put`
- 外部函数：`readl`
- 外部函数：`volatile`
- 大写宏：`AT91_DDRSDRC_LPDDR2_PWOFF`
- 大写宏：`AT91_DDRSDRC_LPR`
- 大写宏：`AT91_DDRSDRC_MD`
- 大写宏：`AT91_DDRSDRC_MDR`
- 大写宏：`BIT`
- 大写宏：`CPU`
- 大写宏：`ENOMEM`
- 大写宏：`IS_ERR`
- 大写宏：`KEY`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`RTC`
- 大写宏：`RTT`
- 大写宏：`SAM9RL`
- 大写宏：`SDRAM0`
- 大写宏：`TLB`
- 外部类型：`Align`
- 外部类型：`Clock`
- 外部类型：`Control`
- 外部类型：`Could`
- 外部类型：`Down`
- 外部类型：`Ensure`
- 外部类型：`Password`
- 外部类型：`Power`
- 外部类型：`Real`
- 外部类型：`Register`
- 外部类型：`Shut`
- 外部类型：`Shutdown`
- 外部类型：`Simple`
- 外部类型：`Status`
- 外部类型：`Timer`
- 外部类型：`Up`
- 外部类型：`Wake`
- 外部类型：`device_node`
- 外部类型：`of_device_id`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-8aef6f0cb4` → 本草稿移入 `cases/defect/auto-linux-8aef6f0cb4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
