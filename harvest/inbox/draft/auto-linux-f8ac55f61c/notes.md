# auto-linux-f8ac55f61c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#ddcd92afaf4439d6cf6f4b5c29f0881cda4188db](https://github.com/torvalds/linux/commit/ddcd92afaf4439d6cf6f4b5c29f0881cda4188db) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 33 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ddcd92afaf4439d6cf6f4b5c29f0881cda4188db (https://github.com/torvalds/linux/commit/ddcd92afaf4439d6cf6f4b5c29f0881cda4188db)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ddcd92afaf4439d6cf6f4b5c29f0881cda4188db Merge tag 'pinctrl-v7.4-4' of git://git.kernel.org/pub/scm/linux/kernel/git/linusw/linux-pinctrl :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -10,6 +10,7 @@
 #include <linux/module.h>
 #include <linux/of.h>
 #include <linux/platform_device.h>
+#include <linux/property.h>
 #include <linux/seq_file.h>
 #include <linux/cleanup.h>
 
@@ -36,6 +37,8 @@ struct lpi_pinctrl {
 	/* Protects from concurrent register updates */
 	struct mutex lock;
 	DECLARE_BITMAP(ever_gpio, MAX_NR_GPIO);
+	/* Pins in gpio-reserved-ranges, possibly protected by the firmware */
+	DECLARE_BITMAP(reserved, MAX_NR_GPIO);
 	const struct lpi_pinctrl_variant_data *data;
 };
 
@@ -167,7 +170,15 @@ static int lpi_gpio_set_mux(struct pinctrl_dev *pctldev, unsigned int function,
 	return pm_runtime_put_autosuspend(pctrl->dev);
 }
 
+static int lpi_gpio_request(struct pinctrl_dev *pctldev, unsigned int offset)
+{
+	struct lpi_pinctrl *pctrl = pinctrl_dev_get_drvdata(pctldev);
+
+	return test_bit(offset, pctrl->reserved) ? -EINVAL : 0;
+}
+
 static const struct pinmux_ops lpi_gpio_pinmux_ops = {
+	.request		= lpi_gpio_request,
 	.get_functions_count	= lpi_gpio_get_functions_count,
 	.get_function_name	= lpi_gpio_get_function_name,
 	.get_function_groups	= lpi_gpio_get_function_groups,
@@ -185,6 +196,10 @@ static int lpi_config_get(struct pinctrl_dev *pctldev,
 	int pull;
 	int ret;
 
+	/* Reserved pins may be protected, reading them can hang the bus */
+	if (test_bit(pin, state->reserved))
+		return -EINVAL;
+
 	ret = lpi_gpio_read(state, pin, LPI_GPIO_CFG_REG, &ctl_reg);
 	if (ret)
 		return ret;
@@ -454,10 +469,14 @@ static void lpi_gpio_dbg_show_one(struct seq_file *s,
 
 static void lpi_gpio_dbg_show(struct seq_file *s, struct gpio_chip *chip)
 {
+	struct lpi_pinctrl *pctrl = gpiochip_get_data(chip);
 	unsigned int gpio = chip->base;
 	unsigned int i;
 
 	for (i = 0; i < chip->ngpio; i++, gpio++) {
+		if (test_bit(i, pctrl->reserved))
+			continue;
+
 		lpi_gpio_dbg_show_one(s, NULL, chip, i, gpio);
 		seq_puts(s, "\n");
 	}
@@ -478,6 +497,41 @@ static const struct gpio_chip lpi_gpio_template = {
 	.dbg_show		= lpi_gpio_dbg_show,
 };
 
+/*
+ * gpiolib applies gpio-reserved-ranges to the GPIO chip's valid mask, but
+ * the GPIO chip is added after the pin controller is registered and
+ * removed before it is unregistered, so keep a copy for the pin controller.
+ */
+static int lpi_init_reserved_pins(struct lpi_pinctrl *pctrl)
+{
+	unsigned int npins = pctrl->data->npins;
+	int count, i, ret;
+
+	count = device_property_count_u32(pctrl->dev, "gpio-reserved-ranges");
+	if (count <= 0 || count % 2)
+		return 0;
+
+	u32 *ranges __free(kfree) = kcalloc(count, sizeof(*ranges), GFP_KERNEL);
+	if (!ranges)
+		return -ENOMEM;
+
+	ret = device_property_read_u32_array(pctrl->dev, "gpio-reserved-ranges",
+					     ranges, count);
+	if (ret)
+		return ret;
+
+	for (i = 0; i < count; i += 2) {
+		u32 start = ranges[i], len = ranges[i + 1];
+
+		if (start >= npins || len > npins - start)
+			continue;
+
+		bitmap_set(pctrl->reserved, start, len);
+	}
+
+	return 0;
+}
+
 static int lpi_build_pin_desc_groups(struct lpi_pinctrl *pctrl)
 {
 	int i, ret;
@@ -523,6 +577,10 @@ int lpi_pinctrl_probe(struct platform_device *pdev)
 	pctrl->data = data;
 	pctrl->dev = &pdev->dev;
 
+	ret = lpi_init_reserved_pins(pctrl);
+	if (ret)
+		return ret;
+
 	pctrl->tlmm_base = devm_platform_ioremap_resource(pdev, 0);
 	if (IS_ERR(pctrl->tlmm_base))
 		return dev_err_probe(dev, PTR_ERR(pctrl->tlmm_base),
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dev_err_probe`
- 外部函数：`devm_platform_ioremap_resource`
- 外部函数：`gpiochip_get_data`
- 外部函数：`ioread32`
- 外部函数：`pinctrl_dev_get_drvdata`
- 外部函数：`pm_runtime_put_autosuspend`
- 外部函数：`pm_runtime_resume_and_get`
- 外部函数：`seq_printf`
- 外部函数：`seq_puts`
- 外部函数：`str_high_low`
- 大写宏：`DECLARE_BITMAP`
- 大写宏：`FIELD_GET`
- 大写宏：`IS_ERR`
- 大写宏：`LPI_FLAG_USE_PREDEFINED_PIN_OFFSET`
- 大写宏：`LPI_GPIO_CFG_REG`
- 大写宏：`LPI_GPIO_FUNCTION_MASK`
- 大写宏：`LPI_GPIO_OE_MASK`
- 大写宏：`LPI_GPIO_OUT_STRENGTH_MASK`
- 大写宏：`LPI_GPIO_PULL_MASK`
- 大写宏：`LPI_GPIO_VALUE_IN_MASK`
- 大写宏：`LPI_GPIO_VALUE_REG`
- 大写宏：`LPI_TLMM_REG_OFFSET`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 外部类型：`Protects`
- 外部类型：`device`
- 外部类型：`gpio_chip`
- 外部类型：`lpi_pinctrl_variant_data`
- 外部类型：`mutex`
- 外部类型：`pinctrl_desc`
- 外部类型：`pinctrl_dev`
- 外部类型：`pinctrl_pin_desc`
- 外部类型：`pinmux_ops`
- 外部类型：`seq_file`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-f8ac55f61c` → 本草稿移入 `cases/defect/auto-linux-f8ac55f61c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
