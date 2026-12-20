# auto-linux-af3abb313f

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
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #89bb779f866a8a849626a6b59adc3853ea6335e0 (https://github.com/torvalds/linux/commit/89bb779f866a8a849626a6b59adc3853ea6335e0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 568；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 89bb779f866a8a849626a6b59adc3853ea6335e0 Merge tag 'firewire-fixes-7.4-final' of git://git.kernel.org/pub/scm/linux/kernel/git/ieee1394/linux1394 :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -31,6 +31,7 @@
 #include <linux/module.h>
 #include <linux/moduleparam.h>
 #include <linux/scatterlist.h>
+#include <linux/sched/mm.h>
 #include <linux/slab.h>
 #include <linux/spinlock.h>
 #include <linux/string.h>
@@ -551,22 +552,30 @@ static int sbp2_send_management_orb(struct sbp2_logical_unit *lu, int node_id,
 {
 	struct fw_device *device = target_parent_device(lu->tgt);
 	struct sbp2_management_orb *orb;
-	unsigned int timeout;
+	unsigned int timeout, noio_flags;
+	__be32 *response_buf;
 	int retval = -ENOMEM;
 
 	if (function == SBP2_LOGOUT_REQUEST && fw_device_is_shutdown(device))
 		return 0;
 
-	orb = kzalloc_obj(*orb, GFP_NOIO);
+	/*
+	 * A reconnect runs while I/O to the device is stalled, so memory
+	 * reclaim must not issue I/O here. A scope also covers allocations
+	 * nested in dma_alloc_coherent().
+	 */
+	noio_flags = memalloc_noio_save();
+
+	orb = kzalloc_obj(*orb, GFP_KERNEL);
 	if (orb == NULL)
-		return -ENOMEM;
+		goto fail_alloc_orb;
 
 	kref_init(&orb->base.kref);
-	orb->response_bus =
-		dma_map_single(device->card->device, &orb->response,
-			       sizeof(orb->response), DMA_FROM_DEVICE);
-	if (dma_mapping_error(device->card->device, orb->response_bus))
-		goto fail_mapping_response;
+	response_buf = dma_alloc_coherent(device->card->device,
+					  sizeof(orb->response),
+					  &orb->response_bus, GFP_KERNEL);
+	if (!response_buf)
+		goto fail_alloc_response;
 
 	orb->request.response.high = 0;
 	orb->request.response.low  = cpu_to_be32(orb->response_bus);
@@ -633,12 +642,15 @@ static int sbp2_send_management_orb(struct sbp2_logical_unit *lu, int node_id,
 	dma_unmap_single(device->card->device, orb->base.request_bus,
 			 sizeof(orb->request), DMA_TO_DEVICE);
  fail_mapping_request:
-	dma_unmap_single(device->card->device, orb->response_bus,
-			 sizeof(orb->response), DMA_FROM_DEVICE);
- fail_mapping_response:
+	memcpy(orb->response, response_buf, sizeof(orb->response));
+	dma_free_coherent(device->card->device, sizeof(orb->response),
+			  response_buf, orb->response_bus);
+ fail_alloc_response:
 	if (response)
 		memcpy(response, orb->response, sizeof(orb->response));
 	kref_put(&orb->base.kref, free_orb);
+ fail_alloc_orb:
+	memalloc_noio_restore(noio_flags);
 
 	return retval;
 }
@@ -1090,7 +1102,7 @@ static void sbp2_init_workarounds(struct sbp2_target *tgt, u32 model,
 
 	if (w)
 		dev_notice(tgt_dev(tgt),
-			   "Please notify linux1394-devel@lists.sf.net "
+			   "Please notify linux1394@lists.linux.dev "
 			   "if you need the workarounds parameter\n");
 
 	if (w & SBP2_WORKAROUND_OVERRIDE)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`container_of`
- 外部函数：`cpu_to_be32`
- 外部函数：`dev_notice`
- 外部函数：`dma_map_single`
- 外部函数：`dma_mapping_error`
- 外部函数：`dma_unmap_single`
- 外部函数：`fw_device_is_shutdown`
- 外部函数：`fw_parent_device`
- 外部函数：`kfree`
- 外部函数：`kref_init`
- 外部函数：`kref_put`
- 外部函数：`kzalloc_obj`
- 外部函数：`memcpy`
- 大写宏：`DMA_FROM_DEVICE`
- 大写宏：`DMA_TO_DEVICE`
- 大写宏：`ENOMEM`
- 大写宏：`GFP_NOIO`
- 大写宏：`NULL`
- 外部类型：`Please`
- 外部类型：`completion`
- 外部类型：`device`
- 外部类型：`dma_addr_t`
- 外部类型：`fw_device`
- 外部类型：`fw_unit`
- 外部类型：`kref`
- 外部类型：`list_head`
- 外部类型：`sbp2_orb`
- 外部类型：`spinlock_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-af3abb313f` → 本草稿移入 `cases/defect/auto-linux-af3abb313f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
