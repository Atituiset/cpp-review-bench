# auto-linux-3461c6b183

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#03b7d7c0643bfc79f56f3b94ba170b808d483b79](https://github.com/torvalds/linux/commit/03b7d7c0643bfc79f56f3b94ba170b808d483b79) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #03b7d7c0643bfc79f56f3b94ba170b808d483b79 (https://github.com/torvalds/linux/commit/03b7d7c0643bfc79f56f3b94ba170b808d483b79)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 03b7d7c0643bfc79f56f3b94ba170b808d483b79 Merge tag 'block-7.4-20261210' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4456,6 +4456,8 @@ static const struct pci_device_id nvme_id_table[] = {
 				NVME_QUIRK_IGNORE_DEV_SUBNQN, },
 	 { PCI_DEVICE(0x1344, 0x5407), /* Micron Technology Inc NVMe SSD */
 		.driver_data = NVME_QUIRK_IGNORE_DEV_SUBNQN },
+	{ PCI_DEVICE(0x1344, 0x5410),	/* Micron 2200 */
+		.driver_data = NVME_QUIRK_DMAPOOL_ALIGN_512, },
 	 { PCI_DEVICE(0x1344, 0x6001),   /* Micron 2100AI/AT NVMe SSD */
 		 .driver_data = NVME_QUIRK_BOGUS_NID |
 				NVME_QUIRK_APST_BUF_512, },
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`NVME_QUIRK_APST_BUF_512`
- 大写宏：`NVME_QUIRK_BOGUS_NID`
- 大写宏：`NVME_QUIRK_IGNORE_DEV_SUBNQN`
- 大写宏：`PCI_DEVICE`
- 大写宏：`SSD`
- 外部类型：`Inc`
- 外部类型：`Micron`
- 外部类型：`NVMe`
- 外部类型：`Technology`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-3461c6b183` → 本草稿移入 `cases/defect/auto-linux-3461c6b183/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
