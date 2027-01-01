# auto-linux-d5b0766e72

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#4282ca8931bb8199f569bb2bb46752b22b6b31f4](https://github.com/torvalds/linux/commit/4282ca8931bb8199f569bb2bb46752b22b6b31f4) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 23 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4282ca8931bb8199f569bb2bb46752b22b6b31f4 (https://github.com/torvalds/linux/commit/4282ca8931bb8199f569bb2bb46752b22b6b31f4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 523；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4282ca8931bb8199f569bb2bb46752b22b6b31f4 Merge tag 'drm-fixes-2027-01-01-1' of https://gitlab.freedesktop.org/drm/kernel :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -498,46 +498,22 @@ int aie2_config_cu(struct amdxdna_hwctx *hwctx,
 	u32 shift = xdna->dev_info->dev_mem_buf_shift;
 	struct config_cu_req req = { 0 };
 	struct xdna_mailbox_msg msg;
-	struct drm_gem_object *gobj;
-	struct amdxdna_gem_obj *abo;
-	int i;
+	u32 i;
 
 	if (!chann)
 		return -ENODEV;
 
 	if (!hwctx->cus)
 		return 0;
 
-	if (hwctx->cus->num_cus > MAX_NUM_CUS) {
-		XDNA_DBG(xdna, "Exceed maximum CU %d", MAX_NUM_CUS);
-		return -EINVAL;
-	}
-
 	for (i = 0; i < hwctx->cus->num_cus; i++) {
-		struct amdxdna_cu_config *cu = &hwctx->cus->cu_configs[i];
-
-		if (XDNA_MBZ_DBG(xdna, cu->pad, sizeof(cu->pad)))
-			return -EINVAL;
-
-		gobj = drm_gem_object_lookup(hwctx->client->filp, cu->cu_bo);
-		if (!gobj) {
-			XDNA_ERR(xdna, "Lookup GEM object failed");
-			return -EINVAL;
-		}
-		abo = to_xdna_obj(gobj);
-
-		if (abo->type != AMDXDNA_BO_DEV) {
-			drm_gem_object_put(gobj);
-			XDNA_ERR(xdna, "Invalid BO type");
-			return -EINVAL;
-		}
+		struct amdxdna_cu_cfg *cu = &hwctx->cus->cfgs[i];
 
 		req.cfgs[i] = FIELD_PREP(AIE2_MSG_CFG_CU_PDI_ADDR,
-					 amdxdna_gem_dev_addr(abo) >> shift);
-		req.cfgs[i] |= FIELD_PREP(AIE2_MSG_CFG_CU_FUNC, cu->cu_func);
+					 cu->dev_addr >> shift);
+		req.cfgs[i] |= FIELD_PREP(AIE2_MSG_CFG_CU_FUNC, cu->func);
 		XDNA_DBG(xdna, "CU %d full addr 0x%llx, cfg 0x%x", i,
-			 amdxdna_gem_dev_addr(abo), req.cfgs[i]);
-		drm_gem_object_put(gobj);
+			 cu->dev_addr, req.cfgs[i]);
 	}
 	req.num_cus = hwctx->cus->num_cus;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`amdxdna_gem_dev_addr`
- 外部函数：`drm_gem_object_lookup`
- 外部函数：`drm_gem_object_put`
- 外部函数：`to_xdna_obj`
- 大写宏：`AIE2_MSG_CFG_CU_FUNC`
- 大写宏：`AIE2_MSG_CFG_CU_PDI_ADDR`
- 大写宏：`AMDXDNA_BO_DEV`
- 大写宏：`EINVAL`
- 大写宏：`ENODEV`
- 大写宏：`FIELD_PREP`
- 大写宏：`GEM`
- 大写宏：`MAX_NUM_CUS`
- 大写宏：`XDNA_DBG`
- 大写宏：`XDNA_ERR`
- 大写宏：`XDNA_MBZ_DBG`
- 外部类型：`Exceed`
- 外部类型：`Invalid`
- 外部类型：`Lookup`
- 外部类型：`amdxdna_cu_config`
- 外部类型：`amdxdna_gem_obj`
- 外部类型：`config_cu_req`
- 外部类型：`drm_gem_object`
- 外部类型：`xdna_mailbox_msg`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-d5b0766e72` → 本草稿移入 `cases/defect/auto-linux-d5b0766e72/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
