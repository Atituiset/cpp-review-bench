# auto-linux-71e9c752bc

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#413d9c0d768deda43cefd1ba0d46bf2452a607d1](https://github.com/torvalds/linux/commit/413d9c0d768deda43cefd1ba0d46bf2452a607d1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 46 |
| 编译错误数（gcc syntax-only） | 64（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #413d9c0d768deda43cefd1ba0d46bf2452a607d1 (https://github.com/torvalds/linux/commit/413d9c0d768deda43cefd1ba0d46bf2452a607d1)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 413d9c0d768deda43cefd1ba0d46bf2452a607d1 Merge tag 'gpio-fixes-for-v7.4-rc7' of git://git.kernel.org/pub/scm/linux/kernel/git/brgl/linux :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2605,6 +2605,7 @@ static int lineinfo_changed_notify(struct notifier_block *nb,
 	ret = gpio_desc_to_lineinfo(desc, &ctx->chg.info, true);
 	if (ret) {
 		fput(fp);
+		kfree(ctx);
 		return NOTIFY_DONE;
 	}
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fput`
- 外部函数：`gpiochip_line_is_valid`
- 外部函数：`gpiod_get_label`
- 外部函数：`gpiod_hwgpio`
- 外部函数：`memset`
- 外部函数：`pinctrl_gpio_can_use_line`
- 外部函数：`strscpy`
- 外部函数：`test_bit`
- 大写宏：`CLASS`
- 大写宏：`ENODEV`
- 大写宏：`GPIO`
- 大写宏：`GPIOD_FLAG_ACTIVE_LOW`
- 大写宏：`GPIOD_FLAG_BIAS_DISABLE`
- 大写宏：`GPIOD_FLAG_EDGE_FALLING`
- 大写宏：`GPIOD_FLAG_EDGE_RISING`
- 大写宏：`GPIOD_FLAG_EVENT_CLOCK_HTE`
- 大写宏：`GPIOD_FLAG_EVENT_CLOCK_REALTIME`
- 大写宏：`GPIOD_FLAG_EXPORT`
- 大写宏：`GPIOD_FLAG_IS_HOGGED`
- 大写宏：`GPIOD_FLAG_IS_OUT`
- 大写宏：`GPIOD_FLAG_OPEN_DRAIN`
- 大写宏：`GPIOD_FLAG_OPEN_SOURCE`
- 大写宏：`GPIOD_FLAG_PULL_DOWN`
- 大写宏：`GPIOD_FLAG_PULL_UP`
- 大写宏：`GPIOD_FLAG_REQUESTED`
- 大写宏：`GPIOD_FLAG_SYSFS`
- 大写宏：`GPIO_V2_LINE_ATTR_ID_DEBOUNCE`
- 大写宏：`GPIO_V2_LINE_FLAG_ACTIVE_LOW`
- 大写宏：`GPIO_V2_LINE_FLAG_BIAS_DISABLED`
- 大写宏：`GPIO_V2_LINE_FLAG_BIAS_PULL_DOWN`
- 大写宏：`GPIO_V2_LINE_FLAG_BIAS_PULL_UP`
- 大写宏：`GPIO_V2_LINE_FLAG_EDGE_FALLING`
- 大写宏：`GPIO_V2_LINE_FLAG_EDGE_RISING`
- 大写宏：`GPIO_V2_LINE_FLAG_EVENT_CLOCK_HTE`
- 大写宏：`GPIO_V2_LINE_FLAG_EVENT_CLOCK_REALTIME`
- 大写宏：`GPIO_V2_LINE_FLAG_INPUT`
- 大写宏：`GPIO_V2_LINE_FLAG_OPEN_DRAIN`
- 大写宏：`GPIO_V2_LINE_FLAG_OPEN_SOURCE`
- 大写宏：`GPIO_V2_LINE_FLAG_OUTPUT`
- 大写宏：`GPIO_V2_LINE_FLAG_USED`
- 大写宏：`NOTIFY_DONE`
- 大写宏：`READ_ONCE`
- 外部类型：`The`
- 外部类型：`Userspace`
- 外部类型：`Worst`
- 外部类型：`gpio_desc`
- 外部类型：`gpio_v2_line_info`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-71e9c752bc` → 本草稿移入 `cases/defect/auto-linux-71e9c752bc/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
