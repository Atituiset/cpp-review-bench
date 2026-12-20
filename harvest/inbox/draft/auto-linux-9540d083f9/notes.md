# auto-linux-9540d083f9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#1e61db4fe7c354e8414e0ea90424301678ab0d41](https://github.com/torvalds/linux/commit/1e61db4fe7c354e8414e0ea90424301678ab0d41) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1e61db4fe7c354e8414e0ea90424301678ab0d41 (https://github.com/torvalds/linux/commit/1e61db4fe7c354e8414e0ea90424301678ab0d41)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 574；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1e61db4fe7c354e8414e0ea90424301678ab0d41 Merge tag 'i2c-fixes-7.4-rc8' of git://git.kernel.org/pub/scm/linux/kernel/git/andi.shyti/linux :: PR 修复动作推断：修复前缓冲区溢出（加长度约束）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -571,21 +571,20 @@ static void mlxbf_i2c_smbus_write_data(struct mlxbf_i2c_priv *priv,
 				       const u8 *data, u8 length, u32 addr,
 				       bool is_master)
 {
-	u8 offset, aligned_length;
+	unsigned int offset;
 	u32 data32;
 
-	aligned_length = round_up(length, 4);
-
 	/*
-	 * Copy data bytes from 4-byte aligned source buffer.
 	 * Data copied to the Master GW Data Descriptor MUST be shifted
 	 * left so the data starts at the MSB of the descriptor registers
 	 * as required by the underlying hardware. Enable byte swapping
 	 * when writing data bytes to the 32 * 32-bit HW Data registers
 	 * a.k.a Master GW Data Descriptor.
 	 */
-	for (offset = 0; offset < aligned_length; offset += sizeof(u32)) {
-		data32 = *((u32 *)(data + offset));
+	for (offset = 0; offset < length; offset += sizeof(u32)) {
+		data32 = 0;
+		memcpy(&data32, data + offset,
+		       min_t(size_t, sizeof(data32), length - offset));
 		if (is_master)
 			iowrite32be(data32, priv->mst->io + addr + offset);
 		else
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`iowrite32be`
- 外部函数：`round_up`
- 大写宏：`MSB`
- 大写宏：`MUST`
- 外部类型：`Copy`
- 外部类型：`Data`
- 外部类型：`Descriptor`
- 外部类型：`Enable`
- 外部类型：`Master`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-9540d083f9` → 本草稿移入 `cases/defect/auto-linux-9540d083f9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
