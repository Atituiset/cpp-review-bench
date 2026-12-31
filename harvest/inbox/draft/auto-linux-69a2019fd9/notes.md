# auto-linux-69a2019fd9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#41fdcfc029eaeaee9e7ef2516544ad487110416e](https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 84 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #41fdcfc029eaeaee9e7ef2516544ad487110416e (https://github.com/torvalds/linux/commit/41fdcfc029eaeaee9e7ef2516544ad487110416e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1174；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 41fdcfc029eaeaee9e7ef2516544ad487110416e Merge tag 'dmaengine-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/vkoul/dmaengine :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -33,6 +33,7 @@
 
 #include <linux/acpi.h>
 #include <linux/acpi_dma.h>
+#include <linux/dcache.h>
 #include <linux/device.h>
 #include <linux/dma-mapping.h>
 #include <linux/dmaengine.h>
@@ -70,8 +71,24 @@ static struct dentry *rootdir;
 
 static void dmaengine_debug_register(struct dma_device *dma_dev)
 {
-	dma_dev->dbg_dev_root = debugfs_create_dir(dev_name(dma_dev->dev),
-						   rootdir);
+	const char *name = dev_name(dma_dev->dev);
+	struct dentry *dentry;
+	char *uniq;
+
+	dentry = debugfs_lookup(name, rootdir);
+	if (dentry) {
+		dput(dentry);
+
+		uniq = kasprintf(GFP_KERNEL, "%s.%d", name, dma_dev->dev_id);
+		if (!uniq)
+			return;
+
+		dma_dev->dbg_dev_root = debugfs_create_dir(uniq, rootdir);
+		kfree(uniq);
+	} else {
+		dma_dev->dbg_dev_root = debugfs_create_dir(name, rootdir);
+	}
+
 	if (IS_ERR(dma_dev->dbg_dev_root))
 		dma_dev->dbg_dev_root = NULL;
 }
@@ -1171,8 +1188,8 @@ static void __dma_async_device_channel_unregister(struct dma_device *device,
 	device->chancnt--;
 	chan->chan_dev->chan = NULL;
 	mutex_unlock(&dma_list_mutex);
-	ida_free(&device->chan_ida, chan->chan_id);
 	device_unregister(dmaengine_chan_dev(chan));
+	ida_free(&device->chan_ida, chan->chan_id);
 	free_percpu(chan->local);
 }
 
@@ -1307,8 +1324,10 @@ int dma_async_device_register(struct dma_device *device)
 		chan->chan_dev->chan = NULL;
 		mutex_unlock(&dma_list_mutex);
 		device_unregister(dmaengine_chan_dev(chan));
+		ida_free(&device->chan_ida, chan->chan_id);
 		free_percpu(chan->local);
 	}
+	ida_free(&dma_ida, device->dev_id);
 	return rc;
 }
 EXPORT_SYMBOL(dma_async_device_register);
@@ -1477,7 +1496,7 @@ static int __init dmaengine_init_unmap_pool(void)
 }
 
 struct dmaengine_unmap_data *
-dmaengine_get_unmap_data(struct device *dev, int nr, gfp_t flags)
+dmaengine_get_unmap_data(struct dma_chan *chan, int nr, gfp_t flags)
 {
 	struct dmaengine_unmap_data *unmap;
 
@@ -1487,7 +1506,7 @@ dmaengine_get_unmap_data(struct device *dev, int nr, gfp_t flags)
 
 	memset(unmap, 0, sizeof(*unmap));
 	kref_init(&unmap->kref);
-	unmap->dev = dev;
+	unmap->dev = dmaengine_get_dma_device(chan);
 	unmap->map_cnt = nr;
 
 	return unmap;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__module_get`
- 外部函数：`__stringify`
- 外部函数：`alloc_percpu`
- 外部函数：`container_of`
- 外部函数：`cpumask_of_node`
- 外部函数：`cpumask_test_cpu`
- 外部函数：`debugfs_create_dir`
- 外部函数：`dev_dbg`
- 外部函数：`dev_err`
- 外部函数：`dev_name`
- 外部函数：`dev_set_name`
- 外部函数：`dev_to_node`
- 外部函数：`device_alloc_chan_resources`
- 外部函数：`device_register`
- 外部函数：`device_release`
- 外部函数：`device_unregister`
- 外部函数：`dma_cap_set`
- 外部函数：`dma_has_cap`
- 外部函数：`dmaengine_chan_dev`
- 外部函数：`for_each_online_cpu`
- 外部函数：`for_each_possible_cpu`
- 外部函数：`free_percpu`
- 外部函数：`ida_alloc`
- 外部函数：`ida_alloc_range`
- 外部函数：`ida_free`
- 外部函数：`ida_init`
- 外部函数：`kfree`
- 外部函数：`kref_get_unless_zero`
- 外部函数：`kref_init`
- 外部函数：`kref_put`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add_tail_rcu`
- 外部函数：`list_del_rcu`
- 外部函数：`lockdep_assert_held`
- 外部函数：`memset`
- 外部函数：`module_put`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`per_cpu_ptr`
- 外部函数：`pr_err`
- 外部函数：`spin_lock_init`
- 外部函数：`synchronize_rcu`
- 外部函数：`try_module_get`
- 外部函数：`typeof`
- 大写宏：`CONFIG_ASYNC_MEMCPY`
- 大写宏：`CONFIG_ASYNC_PQ`
- 大写宏：`CONFIG_ASYNC_TX_DISABLE_PQ_VAL_DMA`
- 大写宏：`CONFIG_ASYNC_TX_DISABLE_XOR_VAL_DMA`
- 大写宏：`CONFIG_ASYNC_TX_DMA`
- 大写宏：`CONFIG_ASYNC_TX_ENABLE_CHANNEL_SWITCH`
- 大写宏：`CONFIG_ASYNC_XOR`
- 大写宏：`DMA_ASYNC_TX`
- 大写宏：`DMA_CHAN_ID_STATIC`
- 大写宏：`DMA_CYCLIC`
- 大写宏：`DMA_INTERLEAVE`
- 大写宏：`DMA_INTERRUPT`
- 大写宏：`DMA_MEMCPY`
- 大写宏：`DMA_MEMSET`
- 大写宏：`DMA_PQ`
- 大写宏：`DMA_PQ_VAL`
- 大写宏：`DMA_PRIVATE`
- 大写宏：`DMA_XOR`
- 大写宏：`DMA_XOR_VAL`
- 大写宏：`EIO`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`EXPORT_SYMBOL`
- 大写宏：`GFP_KERNEL`
- 大写宏：`IS_ENABLED`
- 大写宏：`IS_ERR`
- 大写宏：`NULL`
- 大写宏：`NUMA_NO_NODE`
- 大写宏：`WARN`
- 外部类型：`Always`
- 外部类型：`DMAdevice`
- 外部类型：`Device`
- 外部类型：`Probably`
- 外部类型：`The`
- 外部类型：`device`
- 外部类型：`dma_chan`
- 外部类型：`dma_device`
- 外部类型：`dma_transaction_type`
- 外部类型：`dmaengine_unmap_data`
- 外部类型：`gfp_t`
- 外部类型：`kref`
- 外部类型：`module`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-69a2019fd9` → 本草稿移入 `cases/defect/auto-linux-69a2019fd9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
