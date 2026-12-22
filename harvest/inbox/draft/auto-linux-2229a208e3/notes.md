# auto-linux-2229a208e3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#0eb0c756cbbc8d342547f10ef2b57387d481c32e](https://github.com/torvalds/linux/commit/0eb0c756cbbc8d342547f10ef2b57387d481c32e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 49 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0eb0c756cbbc8d342547f10ef2b57387d481c32e (https://github.com/torvalds/linux/commit/0eb0c756cbbc8d342547f10ef2b57387d481c32e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 276；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0eb0c756cbbc8d342547f10ef2b57387d481c32e Merge tag 'regulator-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/broonie/regulator :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -19,14 +19,10 @@
 #include <linux/regulator/of_regulator.h>
 #include <linux/slab.h>
 
-#include <linux/regulator/arizona-ldo1.h>
-
 #include <linux/mfd/arizona/core.h>
-#include <linux/mfd/arizona/pdata.h>
 #include <linux/mfd/arizona/registers.h>
 
 #include <linux/mfd/madera/core.h>
-#include <linux/mfd/madera/pdata.h>
 #include <linux/mfd/madera/registers.h>
 
 struct arizona_ldo1 {
@@ -35,12 +31,10 @@ struct arizona_ldo1 {
 
 	struct regulator_consumer_supply supply;
 	struct regulator_init_data init_data;
-
-	struct gpio_desc *ena_gpiod;
 };
 
 static int arizona_ldo1_hc_set_voltage_sel(struct regulator_dev *rdev,
-					   unsigned sel)
+					   unsigned int sel)
 {
 	struct regmap *regmap = rdev_get_regmap(rdev);
 	unsigned int val;
@@ -187,46 +181,36 @@ static const struct regulator_init_data madera_ldo1_default = {
 	.num_consumer_supplies = 1,
 };
 
-static int arizona_ldo1_of_get_pdata(struct arizona_ldo1_pdata *pdata,
-				     struct regulator_config *config,
-				     const struct regulator_desc *desc,
-				     bool *external_dcvdd)
+static void arizona_ldo1_of_get_pdata(struct regulator_config *config,
+				      const struct regulator_desc *desc,
+				      bool *external_dcvdd)
 {
 	struct arizona_ldo1 *ldo1 = config->driver_data;
-	struct device_node *np = config->dev->of_node;
-	struct device_node *init_node, *dcvdd_node;
+	struct device_node *np, *dcvdd_node;
 	struct regulator_init_data *init_data;
 
-	init_node = of_get_child_by_name(np, "ldo1");
-	dcvdd_node = of_parse_phandle(np, "DCVDD-supply", 0);
-
-	if (init_node) {
-		config->of_node = init_node;
-
-		init_data = of_get_regulator_init_data(config->dev, init_node,
-						       desc);
-		if (init_data) {
-			init_data->consumer_supplies = &ldo1->supply;
-			init_data->num_consumer_supplies = 1;
-
-			if (dcvdd_node && dcvdd_node != init_node)
-				*external_dcvdd = true;
+	np = dev_of_node(config->dev);
+	if (!np)
+		return;
 
-			pdata->init_data = init_data;
-		}
-	} else if (dcvdd_node) {
-		*external_dcvdd = true;
-	}
+	config->of_node = of_get_child_by_name(np, "ldo1");
 
+	dcvdd_node = of_parse_phandle(np, "DCVDD-supply", 0);
+	*external_dcvdd = dcvdd_node && dcvdd_node != config->of_node;
 	of_node_put(dcvdd_node);
 
-	return 0;
+	init_data = of_get_regulator_init_data(config->dev, config->of_node,
+					       desc);
+	if (init_data) {
+		init_data->consumer_supplies = &ldo1->supply;
+		init_data->num_consumer_supplies = 1;
+		config->init_data = init_data;
+	}
 }
 
 static int arizona_ldo1_common_init(struct platform_device *pdev,
 				    struct arizona_ldo1 *ldo1,
 				    const struct regulator_desc *desc,
-				    struct arizona_ldo1_pdata *pdata,
 				    bool *external_dcvdd)
 {
 	struct device *parent_dev = pdev->dev.parent;
@@ -242,53 +226,31 @@ static int arizona_ldo1_common_init(struct platform_device *pdev,
 	config.dev = parent_dev;
 	config.driver_data = ldo1;
 	config.regmap = ldo1->regmap;
+	config.init_data = &ldo1->init_data;
 
-	if (IS_ENABLED(CONFIG_OF)) {
-		if (!dev_get_platdata(parent_dev)) {
-			ret = arizona_ldo1_of_get_pdata(pdata,
-							&config, desc,
-							external_dcvdd);
-			if (ret < 0)
-				return ret;
-		}
-	}
+	arizona_ldo1_of_get_pdata(&config, desc, external_dcvdd);
 
 	/* We assume that high output = regulator off
 	 * Don't use devm, since we need to get against the parent device
 	 * so clean up would happen at the wrong time
 	 */
 	config.ena_gpiod = gpiod_get_optional(parent_dev, "wlf,ldoena",
-				GPIOD_OUT_LOW | GPIOD_FLAGS_BIT_NONEXCLUSIVE);
-	if (IS_ERR(config.ena_gpiod))
+					      GPIOD_OUT_LOW | GPIOD_FLAGS_BIT_NONEXCLUSIVE);
+	if (IS_ERR(config.ena_gpiod)) {
+		of_node_put(config.of_node);
 		return PTR_ERR(config.ena_gpiod);
-
-	ldo1->ena_gpiod = config.ena_gpiod;
-
-	if (pdata->init_data)
-		config.init_data = pdata->init_data;
-	else
-		config.init_data = &ldo1->init_data;
-
-	/*
-	 * LDO1 can only be used to supply DCVDD so if it has no
-	 * consumers then DCVDD is supplied exter
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dev_err`
- 外部函数：`dev_get_drvdata`
- 外部函数：`dev_get_platdata`
- 外部函数：`devm_kzalloc_obj`
- 外部函数：`devm_regulator_register`
- 外部函数：`gpiod_get_optional`
- 外部函数：`gpiod_put`
- 外部函数：`of_get_child_by_name`
- 外部函数：`of_get_regulator_init_data`
- 外部函数：`of_node_put`
- 外部函数：`of_parse_phandle`
- 外部函数：`platform_get_drvdata`
- 外部函数：`platform_set_drvdata`
- 外部函数：`rdev_get_regmap`
- 大写宏：`CONFIG_OF`
- 大写宏：`DCVDD`
- 大写宏：`ENOMEM`
- 大写宏：`GPIOD_FLAGS_BIT_NONEXCLUSIVE`
- 大写宏：`GPIOD_OUT_LOW`
- 大写宏：`IS_ENABLED`
- 大写宏：`IS_ERR`
- 大写宏：`LDO1`
- 大写宏：`PROBE_FORCE_SYNCHRONOUS`
- 大写宏：`PTR_ERR`
- 大写宏：`WM1814`
- 大写宏：`WM5102`
- 大写宏：`WM5110`
- 大写宏：`WM8280`
- 大写宏：`WM8997`
- 大写宏：`WM8998`
- 外部类型：`Don`
- 外部类型：`Failed`
- 外部类型：`Since`
- 外部类型：`This`
- 外部类型：`We`
- 外部类型：`arizona`
- 外部类型：`arizona_ldo1_pdata`
- 外部类型：`device`
- 外部类型：`device_node`
- 外部类型：`gpio_desc`
- 外部类型：`madera`
- 外部类型：`platform_device`
- 外部类型：`platform_driver`
- 外部类型：`regmap`
- 外部类型：`regulator_config`
- 外部类型：`regulator_consumer_supply`
- 外部类型：`regulator_desc`
- 外部类型：`regulator_dev`
- 外部类型：`regulator_init_data`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2229a208e3` → 本草稿移入 `cases/defect/auto-linux-2229a208e3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
