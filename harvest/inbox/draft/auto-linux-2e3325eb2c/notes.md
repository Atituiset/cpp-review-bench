# auto-linux-2e3325eb2c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#36727e33dc6a7655d52370afb22696a0b418d70c](https://github.com/torvalds/linux/commit/36727e33dc6a7655d52370afb22696a0b418d70c) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #36727e33dc6a7655d52370afb22696a0b418d70c (https://github.com/torvalds/linux/commit/36727e33dc6a7655d52370afb22696a0b418d70c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 511；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 36727e33dc6a7655d52370afb22696a0b418d70c myri10ge: fix arm64 build error :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -504,12 +504,19 @@ static int myri10ge_read_mac_addr(struct myri10ge_priv *mgp)
  * Enable or disable periodic RDMAs from the host to make certain
  * chipsets resend dropped PCIe messages
  */
-
 static void myri10ge_dummy_rdma(struct myri10ge_priv *mgp, int enable)
 {
 	char __iomem *submit;
-	__be32 buf[16] __attribute__ ((__aligned__(8)));
-	u32 dma_low, dma_high;
+	u32 dma_low = MYRI10GE_LOWPART_TO_U32(mgp->cmd_bus);
+	u32 dma_high = MYRI10GE_HIGHPART_TO_U32(mgp->cmd_bus);
+	__be32 buf[16] __aligned(8) = {
+		[0] = htonl(dma_high),			/* confirm addr MSW */
+		[1] = htonl(dma_low),			/* confirm addr LSW */
+		[2] = MYRI10GE_NO_CONFIRM_DATA,		/* confirm data */
+		[3] = htonl(dma_high),			/* dummy addr MSW */
+		[4] = htonl(dma_low),			/* dummy addr LSW */
+		[5] = htonl(enable),			/* enable? */
+	};
 	int i;
 
 	/* clear confirmation addr */
@@ -520,16 +527,6 @@ static void myri10ge_dummy_rdma(struct myri10ge_priv *mgp, int enable)
 	 * response in the confirmation address.  The firmware should
 	 * write a -1 there to indicate it is alive and well
 	 */
-	dma_low = MYRI10GE_LOWPART_TO_U32(mgp->cmd_bus);
-	dma_high = MYRI10GE_HIGHPART_TO_U32(mgp->cmd_bus);
-
-	buf[0] = htonl(dma_high);	/* confirm addr MSW */
-	buf[1] = htonl(dma_low);	/* confirm addr LSW */
-	buf[2] = MYRI10GE_NO_CONFIRM_DATA;	/* confirm data */
-	buf[3] = htonl(dma_high);	/* dummy addr MSW */
-	buf[4] = htonl(dma_low);	/* dummy addr LSW */
-	buf[5] = htonl(enable);	/* enable? */
-
 	submit = mgp->sram + MXGEFW_BOOT_DUMMY_RDMA;
 
 	myri10ge_pio_copy(submit, &buf, sizeof(buf));
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__aligned__`
- 外部函数：`__attribute__`
- 外部函数：`__iowrite64_copy`
- 外部函数：`htonl`
- 外部函数：`myri10ge_dummy_rdma`
- 外部函数：`myri10ge_pio_copy`
- 大写宏：`CONFIG_MYRI10GE_DCA`
- 大写宏：`DEFINE_DMA_UNMAP_ADDR`
- 大写宏：`DEFINE_DMA_UNMAP_LEN`
- 大写宏：`ETH_ALEN`
- 大写宏：`LSW`
- 大写宏：`MSW`
- 大写宏：`MXGEFW_BOOT_DUMMY_RDMA`
- 外部类型：`Enable`
- 外部类型：`PCIe`
- 外部类型：`RDMAs`
- 外部类型：`The`
- 外部类型：`dma_addr_t`
- 外部类型：`mcp_cmd_response`
- 外部类型：`mcp_irq_data`
- 外部类型：`mcp_kreq_ether_recv`
- 外部类型：`mcp_kreq_ether_send`
- 外部类型：`mcp_slot`
- 外部类型：`msix_entry`
- 外部类型：`napi_struct`
- 外部类型：`net_device`
- 外部类型：`page`
- 外部类型：`pci_dev`
- 外部类型：`sk_buff`
- 外部类型：`timer_list`
- 外部类型：`wait_queue_head_t`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-2e3325eb2c` → 本草稿移入 `cases/defect/auto-linux-2e3325eb2c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
