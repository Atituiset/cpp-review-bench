# auto-linux-2a6af13ec6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#d14d00a5fea1ee2540be6a2238314b7ba1e41f86](https://github.com/torvalds/linux/commit/d14d00a5fea1ee2540be6a2238314b7ba1e41f86) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d14d00a5fea1ee2540be6a2238314b7ba1e41f86 (https://github.com/torvalds/linux/commit/d14d00a5fea1ee2540be6a2238314b7ba1e41f86)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 42；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d14d00a5fea1ee2540be6a2238314b7ba1e41f86 Merge tag 'firewire-fixes-7.4-rc6' of git://git.kernel.org/pub/scm/linux/kernel/git/ieee1394/linux1394 :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -39,8 +39,17 @@ int fw_iso_buffer_alloc(struct fw_iso_buffer *buffer, int page_count)
 	// Retrieve noncontiguous pages. The descriptors for 1394 OHCI isochronous DMA contexts
 	// have a set of address and length per each, while the reason to use pages is the
 	// convenience to map them into virtual address space of user process.
-	unsigned long nr_populated = alloc_pages_bulk(GFP_KERNEL | GFP_DMA32 | __GFP_ZERO,
-						      page_count, page_array);
+	// A single call may return fewer pages than requested, e.g. when the per-cpu page lists
+	// are unavailable. Call again until the array is filled, or no progress is made.
+	unsigned long nr_populated = 0;
+	unsigned long last;
+
+	do {
+		last = nr_populated;
+		nr_populated = alloc_pages_bulk(GFP_KERNEL | GFP_DMA32 | __GFP_ZERO, page_count,
+						page_array);
+	} while (nr_populated != page_count && nr_populated != last);
+
 	if (nr_populated != page_count) {
 		// Assuming the above call fills page_array sequentially from the beginning.
 		release_pages(page_array, nr_populated);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`alloc_pages_bulk`
- 外部函数：`release_pages`
- 大写宏：`DMA`
- 大写宏：`GFP_DMA32`
- 大写宏：`GFP_KERNEL`
- 大写宏：`OHCI`
- 外部类型：`Assuming`
- 外部类型：`Retrieve`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2a6af13ec6` → 本草稿移入 `cases/defect/auto-linux-2a6af13ec6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
