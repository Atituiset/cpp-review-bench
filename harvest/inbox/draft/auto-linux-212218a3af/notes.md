# auto-linux-212218a3af

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#37f23d0c103e4c7baf8f1667e5e66150bbad4e5f](https://github.com/torvalds/linux/commit/37f23d0c103e4c7baf8f1667e5e66150bbad4e5f) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 19（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #37f23d0c103e4c7baf8f1667e5e66150bbad4e5f (https://github.com/torvalds/linux/commit/37f23d0c103e4c7baf8f1667e5e66150bbad4e5f)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 958；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 37f23d0c103e4c7baf8f1667e5e66150bbad4e5f Merge tag 'drm-misc-fixes-2026-12-23' of https://gitlab.freedesktop.org/drm/misc/kernel into drm-fixes :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -931,7 +931,8 @@ static int aie2_hwctx_cu_config(struct amdxdna_hwctx *hwctx, void *buf, u32 size
 {
 	struct amdxdna_hwctx_param_config_cu *config = buf;
 	struct amdxdna_dev *xdna = hwctx->client->xdna;
-	u32 total_size;
+	struct amdxdna_hwctx_cus *cus;
+	u32 total_size, i;
 	int ret;
 
 	XDNA_DBG(xdna, "Config %d CU to %s", config->num_cus, hwctx->name);
@@ -948,19 +949,47 @@ static int aie2_hwctx_cu_config(struct amdxdna_hwctx *hwctx, void *buf, u32 size
 		return -EINVAL;
 	}
 
+	if (config->num_cus > MAX_NUM_CUS) {
+		XDNA_DBG(xdna, "Exceed maximum CU %d", MAX_NUM_CUS);
+		return -EINVAL;
+	}
+
 	total_size = struct_size(config, cu_configs, config->num_cus);
 	if (total_size > size) {
 		XDNA_ERR(xdna, "CU config larger than size");
 		return -EINVAL;
 	}
 
-	hwctx->cus = kmemdup(config, total_size, GFP_KERNEL);
-	if (!hwctx->cus)
+	cus = kzalloc_flex(*cus, cfgs, config->num_cus);
+	if (!cus)
 		return -ENOMEM;
 
+	cus->num_cus = config->num_cus;
+	for (i = 0; i < config->num_cus; i++) {
+		struct amdxdna_cu_config *cu = &config->cu_configs[i];
+		struct amdxdna_gem_obj *abo;
+
+		if (XDNA_MBZ_DBG(xdna, cu->pad, sizeof(cu->pad))) {
+			ret = -EINVAL;
+			goto free_cus;
+		}
+
+		abo = amdxdna_gem_get_obj(hwctx->client, cu->cu_bo, AMDXDNA_BO_DEV);
+		if (!abo) {
+			XDNA_DBG(xdna, "Invalid CU BO handle %d", cu->cu_bo);
+			ret = -EINVAL;
+			goto free_cus;
+		}
+
+		cus->cfgs[i].dev_addr = amdxdna_gem_dev_addr(abo);
+		cus->cfgs[i].func = cu->cu_func;
+		amdxdna_gem_put_obj(abo);
+	}
+
+	hwctx->cus = cus;
 	ret = amdxdna_pm_resume_get(xdna);
 	if (ret)
-		goto free_cus;
+		goto clear_cus;
 
 	ret = aie2_config_cu(hwctx, aie2_config_cu_resp_handler);
 	if (ret) {
@@ -974,9 +1003,10 @@ static int aie2_hwctx_cu_config(struct amdxdna_hwctx *hwctx, void *buf, u32 size
 
 pm_suspend_put:
 	amdxdna_pm_suspend_put(xdna);
-free_cus:
-	kfree(hwctx->cus);
+clear_cus:
 	hwctx->cus = NULL;
+free_cus:
+	kfree(cus);
 	return ret;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`aie2_config_cu`
- 外部函数：`amdxdna_pm_resume_get`
- 外部函数：`amdxdna_pm_suspend_put`
- 外部函数：`kfree`
- 外部函数：`kmemdup`
- 外部函数：`struct_size`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`GFP_KERNEL`
- 大写宏：`NULL`
- 大写宏：`XDNA_DBG`
- 大写宏：`XDNA_ERR`
- 外部类型：`Config`
- 外部类型：`amdxdna_dev`
- 外部类型：`amdxdna_hwctx`
- 外部类型：`amdxdna_hwctx_param_config_cu`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-212218a3af` → 本草稿移入 `cases/defect/auto-linux-212218a3af/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
