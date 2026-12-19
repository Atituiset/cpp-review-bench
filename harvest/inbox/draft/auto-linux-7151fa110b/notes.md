# auto-linux-7151fa110b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#6320ee84a35854bb5d2af67975857ffad33b4b23](https://github.com/torvalds/linux/commit/6320ee84a35854bb5d2af67975857ffad33b4b23) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 75 |
| 编译错误数（gcc syntax-only） | 114（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6320ee84a35854bb5d2af67975857ffad33b4b23 (https://github.com/torvalds/linux/commit/6320ee84a35854bb5d2af67975857ffad33b4b23)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1033；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6320ee84a35854bb5d2af67975857ffad33b4b23 Merge tag 'gpio-fixes-for-v7.4' of git://git.kernel.org/pub/scm/linux/kernel/git/brgl/linux :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1029,10 +1029,17 @@ int acpi_dev_gpio_irq_wake_get_by(struct acpi_device *adev, const char *con_id,
 		struct acpi_gpio_info info = {};
 		struct gpio_desc *desc;
 
-		/* Ignore -EPROBE_DEFER, it only matters if idx matches */
-		desc = __acpi_find_gpio(fwnode, con_id, i, true, &info);
-		if (IS_ERR(desc) && PTR_ERR(desc) != -EPROBE_DEFER)
-			return PTR_ERR(desc);
+		struct gpio_device *gdev __free(gpio_device_put) = NULL;
+		scoped_guard(srcu, &gpio_devices_srcu) {
+			desc = __acpi_find_gpio(fwnode, con_id, i, true, &info);
+			if (IS_ERR(desc)) {
+				/* Ignore -EPROBE_DEFER, it only matters if idx matches */
+				if (PTR_ERR(desc) != -EPROBE_DEFER)
+					return PTR_ERR(desc);
+			} else {
+				gdev = gpio_device_get(desc->gdev);
+			}
+		}
 
 		if (info.gpioint && idx++ == index) {
 			unsigned long lflags = GPIO_LOOKUP_FLAGS_DEFAULT;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__acpi_node_get_property_reference`
- 外部函数：`__free`
- 外部函数：`acpi_dev_free_resource_list`
- 外部函数：`acpi_dev_get_resources`
- 外部函数：`acpi_device_handle`
- 外部函数：`acpi_fwnode_handle`
- 外部函数：`acpi_get_handle`
- 外部函数：`acpi_gpio_in_ignore_list`
- 外部函数：`dev_dbg`
- 外部函数：`dev_info`
- 外部函数：`dev_name`
- 外部函数：`gpio_device_find`
- 外部函数：`gpio_device_get_desc`
- 外部函数：`gpio_to_desc`
- 外部函数：`is_acpi_data_node`
- 外部函数：`memset`
- 外部函数：`strcmp`
- 外部函数：`to_acpi_device_node`
- 大写宏：`ACPI`
- 大写宏：`ACPI_ACTIVE_HIGH`
- 大写宏：`ACPI_ACTIVE_LOW`
- 大写宏：`ACPI_FAILURE`
- 大写宏：`ACPI_GPIO_IGNORE_WAKE`
- 大写宏：`ACPI_GPIO_QUIRK_ABSOLUTE_NUMBER`
- 大写宏：`ACPI_GPIO_QUIRK_ONLY_GPIOIO`
- 大写宏：`ACPI_IO_RESTRICT_INPUT`
- 大写宏：`ACPI_IO_RESTRICT_OUTPUT`
- 大写宏：`ACPI_PIN_CONFIG_PULLDOWN`
- 大写宏：`ACPI_PIN_CONFIG_PULLUP`
- 大写宏：`ACPI_RESOURCE_GPIO_TYPE_INT`
- 大写宏：`ACPI_RESOURCE_TYPE_GPIO`
- 大写宏：`ACPI_WAKE_CAPABLE`
- 大写宏：`BIOS`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`ENOENT`
- 大写宏：`EPROBE_DEFER`
- 大写宏：`EPROTO`
- 大写宏：`ERR_PTR`
- 大写宏：`GPIO`
- 大写宏：`GPIOD_ASIS`
- 大写宏：`GPIOD_IN`
- 大写宏：`GPIOD_OUT_HIGH`
- 大写宏：`GPIOD_OUT_LOW`
- 大写宏：`GPIO_ACTIVE_HIGH`
- 大写宏：`GPIO_ACTIVE_LOW`
- 大写宏：`GPIO_LOOKUP_FLAGS_DEFAULT`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 外部类型：`Assume`
- 外部类型：`Documentation`
- 外部类型：`For`
- 外部类型：`GPIOs`
- 外部类型：`GpioInt`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Ignoring`
- 外部类型：`Note`
- 外部类型：`Polarity`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`Therefore`
- 外部类型：`Try`
- 外部类型：`acpi_device`
- 外部类型：`acpi_gpio_mapping`
- 外部类型：`acpi_gpio_params`
- 外部类型：`acpi_resource`
- 外部类型：`acpi_resource_gpio`
- 外部类型：`device`
- 外部类型：`fwnode_handle`
- 外部类型：`fwnode_reference_args`
- 外部类型：`gpio_desc`
- 外部类型：`gpio_device`
- 外部类型：`gpiod_flags`
- 外部类型：`list_head`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-7151fa110b` → 本草稿移入 `cases/defect/auto-linux-7151fa110b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
