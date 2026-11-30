# auto-linux-ec44ebb80a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#2dc1ae5b46584a151fcfda5699e76bf7f6fc577f](https://github.com/torvalds/linux/commit/2dc1ae5b46584a151fcfda5699e76bf7f6fc577f) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 134 |
| 编译错误数（gcc syntax-only） | 124（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2dc1ae5b46584a151fcfda5699e76bf7f6fc577f (https://github.com/torvalds/linux/commit/2dc1ae5b46584a151fcfda5699e76bf7f6fc577f)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 856；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2dc1ae5b46584a151fcfda5699e76bf7f6fc577f Merge tag 'edac_urgent_for_v7.4_rc5' of git://git.kernel.org/pub/scm/linux/kernel/git/ras/ras :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -70,7 +70,7 @@
 #define XDDR5_BUS_WIDTH_32		1
 #define XDDR5_BUS_WIDTH_16		2
 
-#define MC_NAME_LEN			32
+#define RPMSG_CHAN_NAME	"error_ipc"
 
 /**
  * struct ecc_error_info - ECC error log information.
@@ -715,21 +715,21 @@ static int rpmsg_cb(struct rpmsg_device *rpdev, void *data,
 }
 
 static struct rpmsg_device_id amd_rpmsg_id_table[] = {
-	{ .name = "error_ipc" },
+	{ .name = RPMSG_CHAN_NAME },
 	{ },
 };
 MODULE_DEVICE_TABLE(rpmsg, amd_rpmsg_id_table);
 
 static int rpmsg_probe(struct rpmsg_device *rpdev)
 {
-	struct rpmsg_channel_info chinfo;
+	struct rpmsg_channel_info chinfo = {
+		.src	= RPMSG_ADDR_ANY,
+		.dst	= rpdev->dst,
+		.name	= RPMSG_CHAN_NAME,
+	};
 	struct mc_priv *pg;
 
 	pg = (struct mc_priv *)amd_rpmsg_id_table[0].driver_data;
-	chinfo.src = RPMSG_ADDR_ANY;
-	chinfo.dst = rpdev->dst;
-	strscpy(chinfo.name, amd_rpmsg_id_table[0].name,
-		strlen(amd_rpmsg_id_table[0].name));
 
 	pg->ept = rpmsg_create_ept(rpdev, rpmsg_cb, NULL, chinfo);
 	if (!pg->ept)
@@ -765,19 +765,21 @@ static void versal_edac_release(struct device *dev)
 static void remove_one_mc(struct mc_priv *priv, int i)
 {
 	struct mem_ctl_info *mci;
+	struct device *dev;
 
 	mci = priv->mci[i];
-	device_unregister(mci->pdev);
-	edac_mc_del_mc(mci->pdev);
+	dev = mci->pdev;
+
+	edac_mc_del_mc(dev);
 	edac_mc_free(mci);
+	device_unregister(dev);
 }
 
 static int init_one_mc(struct mc_priv *priv, struct platform_device *pdev, int i)
 {
 	u32 num_chans, rank, dwidth, config;
 	struct edac_mc_layer layers[2];
 	struct mem_ctl_info *mci;
-	char name[MC_NAME_LEN];
 	struct device *dev;
 	enum dev_type dt;
 	int rc;
@@ -817,28 +819,31 @@ static int init_one_mc(struct mc_priv *priv, struct platform_device *pdev, int i
 	if (!dev)
 		return rc;
 
+	dev->release = versal_edac_release;
+	device_initialize(dev);
+
+	rc = dev_set_name(dev, "versal-net-ddrmc5-edac-%d", i);
+	if (rc)
+		goto err_put_dev;
+
+	rc = device_add(dev);
+	if (rc)
+		goto err_put_dev;
+
 	mci = edac_mc_alloc(i, ARRAY_SIZE(layers), layers, sizeof(struct mc_priv));
 	if (!mci) {
 		edac_printk(KERN_ERR, EDAC_MC, "Failed memory allocation for MC%d\n", i);
-		goto err_dev_free;
+		rc = -ENOMEM;
+		goto err_dev_del;
 	}
 
-	sprintf(name, "versal-net-ddrmc5-edac-%d", i);
-
-	dev->init_name = name;
-	dev->release = versal_edac_release;
-
-	rc = device_register(dev);
-	if (rc)
-		goto err_mc_free;
-
 	mci->pdev = dev;
 	mc_init(mci, dev);
 
 	rc = edac_mc_add_mc(mci);
 	if (rc) {
 		edac_printk(KERN_ERR, EDAC_MC, "Failed to register MC%d with EDAC core\n", i);
-		goto err_unreg;
+		goto err_mc_free;
 	}
 
 	priv->mci[i] = mci;
@@ -848,12 +853,12 @@ static int init_one_mc(struct mc_priv *priv, struct platform_device *pdev, int i
 
 	return 0;
 
-err_unreg:
-	device_unregister(mci->pdev);
 err_mc_free:
 	edac_mc_free(mci);
-err_dev_free:
-	kfree(dev);
+err_dev_del:
+	device_del(dev);
+err_put_dev:
+	put_device(dev);
 
 	return rc;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cdx_mcdi_process_cmd`
- 外部函数：`dev_get_drvdata`
- 外部函数：`dev_name`
- 外部函数：`device_register`
- 外部函数：`device_unregister`
- 外部函数：`edac_dbg`
- 外部函数：`edac_mc_add_mc`
- 外部函数：`edac_mc_alloc`
- 外部函数：`edac_mc_del_mc`
- 外部函数：`edac_mc_free`
- 外部函数：`edac_mc_handle_error`
- 外部函数：`edac_printk`
- 外部函数：`kfree`
- 外部函数：`log_non_standard_event`
- 外部函数：`memory_failure`
- 外部函数：`memset`
- 外部函数：`rpmsg_create_ept`
- 外部函数：`snprintf`
- 外部函数：`sprintf`
- 外部函数：`strlen`
- 外部函数：`strscpy`
- 外部函数：`versal_edac_release`
- 大写宏：`ADEC1`
- 大写宏：`ADEC10`
- 大写宏：`ADEC11`
- 大写宏：`ADEC12`
- 大写宏：`ADEC13`
- 大写宏：`ADEC14`
- 大写宏：`ADEC2`
- 大写宏：`ADEC3`
- 大写宏：`ADEC4`
- 大写宏：`ADEC5`
- 大写宏：`ADEC6`
- 大写宏：`ADEC7`
- 大写宏：`ADEC8`
- 大写宏：`ADEC9`
- 大写宏：`AFIFM`
- 大写宏：`AFIFS`
- 大写宏：`APU`
- 大写宏：`ARRAY_SIZE`
- 大写宏：`BIT`
- 大写宏：`CFRAME`
- 大写宏：`CFU`
- 大写宏：`CONFIG_MEMORY_FAILURE`
- 大写宏：`CRAM`
- 大写宏：`DATA`
- 大写宏：`DDR5`
- 大写宏：`DDRMC`
- 大写宏：`DEV_X16`
- 大写宏：`ECC`
- 大写宏：`ECCR0_ADDR_HI`
- 大写宏：`ECCR0_ADDR_LO`
- 大写宏：`ECCR0_ERR_STATUS`
- 大写宏：`ECCR0_PAR`
- 大写宏：`ECCR1_ADDR_HI`
- 大写宏：`ECCR1_ADDR_LO`
- 大写宏：`ECCR1_ERR_STATUS`
- 大写宏：`ECCR1_PAR`
- 大写宏：`EDAC`
- 大写宏：`EDAC_FLAG_NONE`
- 大写宏：`EDAC_FLAG_SECDED`
- 大写宏：`EDAC_MC`
- 大写宏：`EDAC_OPSTATE_INT`
- 大写宏：`EDAC_SECDED`
- 大写宏：`ERR`
- 大写宏：`FIELD_GET`
- 大写宏：`FPD_INT_WRAP`
- 大写宏：`FPX`
- 大写宏：`GENMASK`
- 大写宏：`GIC`
- 大写宏：`HNICX`
- 大写宏：`HW_EVENT_ERR_CORRECTED`
- 大写宏：`HW_EVENT_ERR_UNCORRECTED`
- 大写宏：`INT_FPD`
- 大写宏：`INT_IOU`
- 大写宏：`INT_LPD`
- 大写宏：`INT_OCM`
- 大写宏：`IPI`
- 大写宏：`ISR`
- 大写宏：`IS_ENABLED`
- 大写宏：`KERN_ERR`
- 大写宏：`LPX`
- 大写宏：`MEM_DDR5`
- 大写宏：`MEM_FLAG_DDR5`
- 大写宏：`MF_ACTION_REQUIRED`
- 大写宏：`MMCM`
- 大写宏：`MODULE_DEVICE_TABLE`
- 大写宏：`NULL`
- 大写宏：`OCM0`
- 大写宏：`OCM1`
- 大写宏：`PARITY`
- 大写宏：`PHYS_PFN`
- 大写宏：`PMC`
- 大写宏：`PSM`
- 大写宏：`PSX_CMN_3`
- 大写宏：`RPMSG_ADDR_ANY`
- 大写宏：`RPU`
- 大写宏：`SCRUB_HW_SRC`
- 大写宏：`SCRUB_NONE`
- 大写宏：`SPLITTER`
- 大写宏：`SZ_1M`
- 大写宏：`VERSAL_EDAC_ERR_ID`
- 大写宏：`WARN_ON_ONCE`
- 大写宏：`WWDT1`
- 外部类型：`Addr`
- 外部类型：`Cluster`
- 外部类型：`Construct`
- 外部类型：`Controller`
- 外部类型：`Convert`
- 外部类型：`Correctable`
- 外部类型：`Distribute`
- 外部类型：`Distributor`
- 外部类型：`Error`
- 外部类型：`Failed`
- 外部类型：`General`
- 外部类型：`Initialize`
- 外部类型：`Microblaze`
- 外部类型：`Non`
- 外部类型：`Poison`
- 外部类型：`Software`
- 外部类型：`Sysmon`
- 外部类型：`The`
- 外部类型：`Un`
- 外部类型：`VersalNET`
- 外部类型：`cdx_dword`
- 外部类型：`csrow_info`
- 外部类型：`dev_type`
- 外部类型：`device`
- 外部类型：`dimm_info`
- 外部类型：`ecc_status`
- 外部类型：`edac_mc_layer`
- 外部类型：`guid_t`
- 外部类型：`mc_priv`
- 外部类型：`mem_ctl_info`
- 外部类型：`phys_addr_t`
- 外部类型：`platform_device`
- 外部类型：`rpmsg_channel_info`
- 外部类型：`rpmsg_device`
- 外部类型：`rpmsg_device_id`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-ec44ebb80a` → 本草稿移入 `cases/defect/auto-linux-ec44ebb80a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
