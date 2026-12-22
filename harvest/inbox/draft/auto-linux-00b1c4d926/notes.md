# auto-linux-00b1c4d926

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
| 外部依赖数（dep_count） | 35 |
| 编译错误数（gcc syntax-only） | 45（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0eb0c756cbbc8d342547f10ef2b57387d481c32e (https://github.com/torvalds/linux/commit/0eb0c756cbbc8d342547f10ef2b57387d481c32e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 157；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0eb0c756cbbc8d342547f10ef2b57387d481c32e Merge tag 'regulator-v7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/broonie/regulator :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -114,26 +114,33 @@ static const unsigned int aat2870_ldo_voltages[] = {
 		},					\
 	}
 
-static struct aat2870_regulator aat2870_regulators[] = {
+static const struct aat2870_regulator aat2870_regulators[] = {
 	AAT2870_LDO(LDOA),
 	AAT2870_LDO(LDOB),
 	AAT2870_LDO(LDOC),
 	AAT2870_LDO(LDOD),
 };
 
-static struct aat2870_regulator *aat2870_get_regulator(int id)
+static struct aat2870_regulator *aat2870_get_regulator(struct device *dev,
+						       int id)
 {
-	struct aat2870_regulator *ri = NULL;
+	const struct aat2870_regulator *template = NULL;
+	struct aat2870_regulator *ri;
 	int i;
 
 	for (i = 0; i < ARRAY_SIZE(aat2870_regulators); i++) {
-		ri = &aat2870_regulators[i];
-		if (ri->desc.id == id)
+		if (aat2870_regulators[i].desc.id == id) {
+			template = &aat2870_regulators[i];
 			break;
+		}
 	}
 
-	if (i == ARRAY_SIZE(aat2870_regulators))
-		return NULL;
+	if (!template)
+		return ERR_PTR(-EINVAL);
+
+	ri = devm_kmemdup(dev, template, sizeof(*ri), GFP_KERNEL);
+	if (!ri)
+		return ERR_PTR(-ENOMEM);
 
 	ri->enable_addr = AAT2870_LDO_EN;
 	ri->enable_shift = id - AAT2870_ID_LDOA;
@@ -153,10 +160,11 @@ static int aat2870_regulator_probe(struct platform_device *pdev)
 	struct regulator_config config = { };
 	struct regulator_dev *rdev;
 
-	ri = aat2870_get_regulator(pdev->id);
-	if (!ri) {
-		dev_err(&pdev->dev, "Invalid device ID, %d\n", pdev->id);
-		return -EINVAL;
+	ri = aat2870_get_regulator(&pdev->dev, pdev->id);
+	if (IS_ERR(ri)) {
+		if (PTR_ERR(ri) == -EINVAL)
+			dev_err(&pdev->dev, "Invalid device ID, %d\n", pdev->id);
+		return PTR_ERR(ri);
 	}
 	ri->aat2870 = dev_get_drvdata(pdev->dev.parent);
 
@@ -182,18 +190,7 @@ static struct platform_driver aat2870_regulator_driver = {
 	},
 	.probe	= aat2870_regulator_probe,
 };
-
-static int __init aat2870_regulator_init(void)
-{
-	return platform_driver_register(&aat2870_regulator_driver);
-}
-subsys_initcall(aat2870_regulator_init);
-
-static void __exit aat2870_regulator_exit(void)
-{
-	platform_driver_unregister(&aat2870_regulator_driver);
-}
-module_exit(aat2870_regulator_exit);
+subsys_platform_driver(aat2870_regulator_driver);
 
 MODULE_DESCRIPTION("AnalogicTech AAT2870 Regulator");
 MODULE_LICENSE("GPL");
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dev_err`
- 外部函数：`dev_get_drvdata`
- 外部函数：`dev_get_platdata`
- 外部函数：`devm_regulator_register`
- 外部函数：`module_exit`
- 外部函数：`platform_driver_register`
- 外部函数：`platform_driver_unregister`
- 外部函数：`platform_set_drvdata`
- 外部函数：`subsys_initcall`
- 大写宏：`AAT2870`
- 大写宏：`AAT2870_ID_`
- 大写宏：`AAT2870_ID_LDOA`
- 大写宏：`AAT2870_LDO_EN`
- 大写宏：`ARRAY_SIZE`
- 大写宏：`EINVAL`
- 大写宏：`GPL`
- 大写宏：`IS_ERR`
- 大写宏：`LDOA`
- 大写宏：`LDOB`
- 大写宏：`LDOC`
- 大写宏：`LDOD`
- 大写宏：`MODULE_DESCRIPTION`
- 大写宏：`MODULE_LICENSE`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`REGULATOR_VOLTAGE`
- 大写宏：`THIS_MODULE`
- 外部类型：`AnalogicTech`
- 外部类型：`Failed`
- 外部类型：`Invalid`
- 外部类型：`Regulator`
- 外部类型：`aat2870_data`
- 外部类型：`platform_device`
- 外部类型：`regulator_config`
- 外部类型：`regulator_desc`
- 外部类型：`regulator_dev`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-00b1c4d926` → 本草稿移入 `cases/defect/auto-linux-00b1c4d926/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
