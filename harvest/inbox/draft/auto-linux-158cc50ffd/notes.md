# auto-linux-158cc50ffd

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#89bb779f866a8a849626a6b59adc3853ea6335e0](https://github.com/torvalds/linux/commit/89bb779f866a8a849626a6b59adc3853ea6335e0) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 39 |
| 编译错误数（gcc syntax-only） | 56（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #89bb779f866a8a849626a6b59adc3853ea6335e0 (https://github.com/torvalds/linux/commit/89bb779f866a8a849626a6b59adc3853ea6335e0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 89bb779f866a8a849626a6b59adc3853ea6335e0 Merge tag 'firewire-fixes-7.4-final' of git://git.kernel.org/pub/scm/linux/kernel/git/ieee1394/linux1394 :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3258,6 +3258,7 @@ static void ohci_free_iso_context(struct fw_iso_context *base)
 	int index;
 
 	ohci_stop_iso(base);
+	disable_work_sync(&base->work);
 	context_release(&ctx->context);
 
 	if (base->type != FW_ISO_CONTEXT_RECEIVE_MULTICHANNEL) {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__aligned`
- 外部函数：`active`
- 外部函数：`container_of`
- 外部函数：`dev_err`
- 外部函数：`dmam_free_coherent`
- 外部函数：`fw_ohci`
- 外部函数：`ohci_err`
- 外部函数：`readl`
- 外部函数：`udelay`
- 外部函数：`writel`
- 大写宏：`AR_BUFFER_SIZE`
- 大写宏：`DIV_ROUND_UP`
- 大写宏：`DMA`
- 大写宏：`FW_ISO_CONTEXT_RECEIVE`
- 大写宏：`FW_ISO_CONTEXT_RECEIVE_MULTICHANNEL`
- 大写宏：`FW_ISO_CONTEXT_TRANSMIT`
- 大写宏：`MAX`
- 大写宏：`PAGE_SIZE`
- 外部类型：`Do`
- 外部类型：`Head`
- 外部类型：`It`
- 外部类型：`List`
- 外部类型：`Never`
- 外部类型：`OHCI1394_IsoRecvIntMaskClear`
- 外部类型：`OHCI1394_IsoXmitIntMaskClear`
- 外部类型：`OHCI1394_Version`
- 外部类型：`Pointer`
- 外部类型：`Spinlock`
- 外部类型：`The`
- 外部类型：`descriptor_callback_t`
- 外部类型：`dma_addr_t`
- 外部类型：`fw_card`
- 外部类型：`fw_iso_context`
- 外部类型：`iso_context`
- 外部类型：`list_head`
- 外部类型：`mutex`
- 外部类型：`page`
- 外部类型：`size_t`
- 外部类型：`spinlock_t`
- 外部类型：`work_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-158cc50ffd` → 本草稿移入 `cases/defect/auto-linux-158cc50ffd/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
