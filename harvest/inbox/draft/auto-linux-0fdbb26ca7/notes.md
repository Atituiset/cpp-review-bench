# auto-linux-0fdbb26ca7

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
| 外部依赖数（dep_count） | 55 |
| 编译错误数（gcc syntax-only） | 73（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #19ccdec18fd37b0d8444f1eccf231f2e344450a2 (https://github.com/torvalds/linux/commit/19ccdec18fd37b0d8444f1eccf231f2e344450a2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 377；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 19ccdec18fd37b0d8444f1eccf231f2e344450a2 Merge tag 'for-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/sre/linux-power-supply :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -374,21 +374,15 @@ static int at91_reset_probe(struct platform_device *pdev)
 	reset->nb.notifier_call = at91_reset;
 	reset->nb.priority = 192;
 
-	reset->sclk = devm_clk_get(&pdev->dev, NULL);
+	reset->sclk = devm_clk_get_enabled(&pdev->dev, NULL);
 	if (IS_ERR(reset->sclk))
 		return PTR_ERR(reset->sclk);
 
-	ret = clk_prepare_enable(reset->sclk);
-	if (ret) {
-		dev_err(&pdev->dev, "Could not enable slow clock\n");
-		return ret;
-	}
-
 	platform_set_drvdata(pdev, reset);
 
 	ret = at91_rcdev_init(reset, pdev);
 	if (ret)
-		goto disable_clk;
+		return ret;
 
 	if (of_device_is_compatible(pdev->dev.of_node, "microchip,sam9x60-rstc")) {
 		u32 val = readl(reset->rstc_base + AT91_RSTC_MR);
@@ -399,7 +393,7 @@ static int at91_reset_probe(struct platform_device *pdev)
 
 	ret = register_restart_handler(&reset->nb);
 	if (ret)
-		goto disable_clk;
+		return ret;
 
 	ret = device_create_file(&pdev->dev, &dev_attr_power_on_reason);
 	if (ret) {
@@ -410,18 +404,13 @@ static int at91_reset_probe(struct platform_device *pdev)
 	dev_info(&pdev->dev, "Starting after %s\n", at91_reset_reason(reset));
 
 	return 0;
-
-disable_clk:
-	clk_disable_unprepare(reset->sclk);
-	return ret;
 }
 
 static void at91_reset_remove(struct platform_device *pdev)
 {
 	struct at91_reset *reset = platform_get_drvdata(pdev);
 
 	unregister_restart_handler(&reset->nb);
-	clk_disable_unprepare(reset->sclk);
 }
 
 static struct platform_driver at91_reset_driver = {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`clk_disable_unprepare`
- 外部函数：`clk_prepare_enable`
- 外部函数：`container_of`
- 外部函数：`dev_err`
- 外部函数：`dev_info`
- 外部函数：`device_create_file`
- 外部函数：`devm_clk_get`
- 外部函数：`devm_of_iomap`
- 外部函数：`devm_reset_controller_register`
- 外部函数：`of_device_is_compatible`
- 外部函数：`platform_get_drvdata`
- 外部函数：`platform_set_drvdata`
- 外部函数：`readl`
- 外部函数：`register_restart_handler`
- 外部函数：`spin_lock_init`
- 外部函数：`to_at91_reset`
- 外部函数：`unregister_restart_handler`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`GENMASK`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`POWER_ON_REASON_BROWN_OUT`
- 大写宏：`POWER_ON_REASON_CPU_CLK_FAIL`
- 大写宏：`POWER_ON_REASON_REGULAR`
- 大写宏：`POWER_ON_REASON_RST_BTN`
- 大写宏：`POWER_ON_REASON_RTC`
- 大写宏：`POWER_ON_REASON_SOFTWARE`
- 大写宏：`POWER_ON_REASON_UNKNOWN`
- 大写宏：`POWER_ON_REASON_WATCHDOG`
- 大写宏：`POWER_ON_REASON_XTAL_FAIL`
- 大写宏：`PTR_ERR`
- 大写宏：`RESET_TYPE_CPU_FAIL`
- 大写宏：`RESET_TYPE_GENERAL`
- 大写宏：`RESET_TYPE_SOFTWARE`
- 大写宏：`RESET_TYPE_ULP2`
- 大写宏：`RESET_TYPE_USER`
- 大写宏：`RESET_TYPE_WAKEUP`
- 大写宏：`RESET_TYPE_WATCHDOG`
- 大写宏：`RESET_TYPE_XTAL_FAIL`
- 大写宏：`THIS_MODULE`
- 外部类型：`Controller`
- 外部类型：`Could`
- 外部类型：`Mode`
- 外部类型：`Register`
- 外部类型：`Reset`
- 外部类型：`Starting`
- 外部类型：`Status`
- 外部类型：`Type`
- 外部类型：`clk`
- 外部类型：`notifier_block`
- 外部类型：`of_phandle_args`
- 外部类型：`platform_device`
- 外部类型：`platform_driver`
- 外部类型：`reset_controller_dev`
- 外部类型：`spinlock_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-0fdbb26ca7` → 本草稿移入 `cases/defect/auto-linux-0fdbb26ca7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
