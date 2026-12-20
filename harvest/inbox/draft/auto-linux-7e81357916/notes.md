# auto-linux-7e81357916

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
| 外部依赖数（dep_count） | 61 |
| 编译错误数（gcc syntax-only） | 58（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1e61db4fe7c354e8414e0ea90424301678ab0d41 (https://github.com/torvalds/linux/commit/1e61db4fe7c354e8414e0ea90424301678ab0d41)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 472；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1e61db4fe7c354e8414e0ea90424301678ab0d41 Merge tag 'i2c-fixes-7.4-rc8' of git://git.kernel.org/pub/scm/linux/kernel/git/andi.shyti/linux :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -469,11 +469,26 @@ static void i2c_imx_dma_callback(void *arg)
 	struct imx_i2c_struct *i2c_imx = (struct imx_i2c_struct *)arg;
 	struct imx_i2c_dma *dma = i2c_imx->dma;
 
-	dma_unmap_single(dma->chan_using->device->dev, dma->dma_buf,
-			dma->dma_len, dma->dma_data_dir);
 	complete(&dma->cmd_complete);
 }
 
+static int i2c_imx_dma_wait(struct imx_i2c_struct *i2c_imx)
+{
+	struct imx_i2c_dma *dma = i2c_imx->dma;
+	int result = 0;
+
+	if (!wait_for_completion_timeout(&dma->cmd_complete,
+					 msecs_to_jiffies(DMA_TIMEOUT)))
+		result = -ETIMEDOUT;
+
+	if (result)
+		dmaengine_terminate_sync(dma->chan_using);
+	dma_unmap_single(dma->chan_using->device->dev, dma->dma_buf,
+			 dma->dma_len, dma->dma_data_dir);
+
+	return result;
+}
+
 static int i2c_imx_dma_xfer(struct imx_i2c_struct *i2c_imx,
 					struct i2c_msg *msgs)
 {
@@ -1192,7 +1207,6 @@ static int i2c_imx_dma_write(struct imx_i2c_struct *i2c_imx,
 					struct i2c_msg *msgs)
 {
 	int result;
-	unsigned long time_left;
 	unsigned int temp = 0;
 	unsigned long orig_jiffies = jiffies;
 	struct imx_i2c_dma *dma = i2c_imx->dma;
@@ -1217,13 +1231,9 @@ static int i2c_imx_dma_write(struct imx_i2c_struct *i2c_imx,
 	 * The first byte must be transmitted by the CPU.
 	 */
 	imx_i2c_write_reg(i2c_imx_addr_byte(msgs), i2c_imx, IMX_I2C_I2DR);
-	time_left = wait_for_completion_timeout(
-				&i2c_imx->dma->cmd_complete,
-				msecs_to_jiffies(DMA_TIMEOUT));
-	if (time_left == 0) {
-		dmaengine_terminate_sync(dma->chan_using);
-		return -ETIMEDOUT;
-	}
+	result = i2c_imx_dma_wait(i2c_imx);
+	if (result)
+		return result;
 
 	/* Waiting for transfer complete. */
 	while (1) {
@@ -1298,7 +1308,6 @@ static int i2c_imx_dma_read(struct imx_i2c_struct *i2c_imx,
 			struct i2c_msg *msgs, bool is_lastmsg)
 {
 	int result;
-	unsigned long time_left;
 	unsigned int temp;
 	unsigned long orig_jiffies = jiffies;
 	struct imx_i2c_dma *dma = i2c_imx->dma;
@@ -1321,13 +1330,9 @@ static int i2c_imx_dma_read(struct imx_i2c_struct *i2c_imx,
 	if (result)
 		return result;
 
-	time_left = wait_for_completion_timeout(
-				&i2c_imx->dma->cmd_complete,
-				msecs_to_jiffies(DMA_TIMEOUT));
-	if (time_left == 0) {
-		dmaengine_terminate_sync(dma->chan_using);
-		return -ETIMEDOUT;
-	}
+	result = i2c_imx_dma_wait(i2c_imx);
+	if (result)
+		return result;
 
 	/* waiting for transfer complete. */
 	while (1) {
@@ -1657,6 +1662,8 @@ static int i2c_imx_xfer_common(struct i2c_adapter *adapter,
 	if (result)
 		return result;
 
+	i2c_imx->i2csr = 0;
+
 	/* Start I2C transfer */
 	result = i2c_imx_start(i2c_imx, atomic);
 	if (result) {
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`complete`
- 外部函数：`dev_dbg`
- 外部函数：`dma_unmap_single`
- 外部函数：`dmaengine_terminate_sync`
- 外部函数：`i2c_8bit_addr_from_msg`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`readb`
- 外部函数：`schedule`
- 外部函数：`time_after`
- 外部函数：`udelay`
- 外部函数：`usleep_range`
- 外部函数：`wait_for_completion_timeout`
- 外部函数：`writeb`
- 大写宏：`CPU`
- 大写宏：`EAGAIN`
- 大写宏：`ERR007805`
- 大写宏：`ETIMEDOUT`
- 大写宏：`I2C`
- 大写宏：`I2C_M_REV_DIR_ADDR`
- 大写宏：`IMX1_I2C`
- 大写宏：`IMX21_I2C`
- 大写宏：`IMX_I2C_STATE_DMA`
- 大写宏：`IMX_I2C_STATE_DONE`
- 大写宏：`IMX_I2C_STATE_FAILED`
- 大写宏：`IMX_I2C_STATE_READ`
- 大写宏：`IMX_I2C_STATE_READ_BLOCK_DATA`
- 大写宏：`IMX_I2C_STATE_READ_BLOCK_DATA_LEN`
- 大写宏：`IMX_I2C_STATE_READ_CONTINUE`
- 大写宏：`IMX_I2C_STATE_WRITE`
- 大写宏：`S32G_I2C`
- 大写宏：`SCL`
- 大写宏：`VF610_I2C`
- 大写宏：`W0C`
- 大写宏：`W1C`
- 外部类型：`Disable`
- 外部类型：`Enable`
- 外部类型：`Errata`
- 外部类型：`For`
- 外部类型：`Here`
- 外部类型：`Start`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Vybrid`
- 外部类型：`Wait`
- 外部类型：`When`
- 外部类型：`clk`
- 外部类型：`completion`
- 外部类型：`dma_addr_t`
- 外部类型：`dma_chan`
- 外部类型：`dma_data_direction`
- 外部类型：`dma_transfer_direction`
- 外部类型：`hrtimer`
- 外部类型：`i2c_adapter`
- 外部类型：`i2c_bus_recovery_info`
- 外部类型：`i2c_client`
- 外部类型：`i2c_msg`
- 外部类型：`i2c_slave_event`
- 外部类型：`notifier_block`
- 外部类型：`spinlock_t`
- 外部类型：`wait_queue_head_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-7e81357916` → 本草稿移入 `cases/defect/auto-linux-7e81357916/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
