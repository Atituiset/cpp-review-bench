# auto-linux-d82caf4cf3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#637a262b6596aa8e6fee44962fcbc3cacf8b66be](https://github.com/torvalds/linux/commit/637a262b6596aa8e6fee44962fcbc3cacf8b66be) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 63 |
| 编译错误数（gcc syntax-only） | 53（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #637a262b6596aa8e6fee44962fcbc3cacf8b66be (https://github.com/torvalds/linux/commit/637a262b6596aa8e6fee44962fcbc3cacf8b66be)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1951；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 637a262b6596aa8e6fee44962fcbc3cacf8b66be drm/nouveau/mmu: sparsify bootstrapped BAR2 VMM :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -704,6 +704,9 @@ nvkm_vmm_ptes_unmap(struct nvkm_vmm *vmm, const struct nvkm_vmm_page *page,
 {
 	const struct nvkm_vmm_desc_func *func = page->desc->func;
 
+	if (vmm->bootstrapped && (page->type & NVKM_VMM_PAGE_SPARSE))
+		sparse = true;
+
 	mutex_lock(&vmm->mutex.map);
 	nvkm_vmm_iter(vmm, page, addr, size, "unmap", false, pfn,
 		      NULL, NULL, NULL,
@@ -765,6 +768,9 @@ __nvkm_vmm_ptes_unmap_put(struct nvkm_vmm *vmm, const struct nvkm_vmm_page *page
 {
 	const struct nvkm_vmm_desc_func *func = page->desc->func;
 
+	if (vmm->bootstrapped && (page->type & NVKM_VMM_PAGE_SPARSE))
+		sparse = true;
+
 	nvkm_vmm_iter(vmm, page, addr, size, "unmap + unref",
 		      false, pfn, nvkm_vmm_unref_ptes, NULL, NULL,
 		      sparse ? func->sparse : func->invalid ? func->invalid :
@@ -1948,13 +1954,19 @@ nvkm_vmm_boot(struct nvkm_vmm *vmm)
 	while (page[1].shift)
 		page++;
 
-	ret = nvkm_vmm_ptes_get(vmm, page, vmm->start, limit);
+	if (page->type & NVKM_VMM_PAGE_SPARSE) {
+		mutex_lock(&vmm->mutex.ref);
+		ret = nvkm_vmm_ptes_sparse_get(vmm, page, vmm->start, limit);
+		mutex_unlock(&vmm->mutex.ref);
+	} else {
+		ret = nvkm_vmm_ptes_get(vmm, page, vmm->start, limit);
+	}
 	if (ret)
 		return ret;
 
+	vmm->bootstrapped = true;
 	nvkm_vmm_iter(vmm, page, vmm->start, limit, "bootstrap", false, false,
 		      nvkm_vmm_boot_ptes, NULL, NULL, NULL);
-	vmm->bootstrapped = true;
 	return 0;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dma_unmap_page`
- 外部函数：`flush`
- 外部函数：`invalid`
- 外部函数：`kfree`
- 外部函数：`kvfree`
- 外部函数：`min`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`nvkm_memory_boot`
- 外部函数：`nvkm_mmu_ptc_put`
- 外部函数：`nvkm_vmm_boot_ptes`
- 外部函数：`nvkm_vmm_flush_mark`
- 外部函数：`nvkm_vmm_ptes_put_locked`
- 外部函数：`pde`
- 外部函数：`pfn_clear`
- 外部函数：`pfn_unmap`
- 外部函数：`sparse`
- 外部函数：`sprintf`
- 外部函数：`state`
- 外部函数：`unmap`
- 大写宏：`ENOMEM`
- 大写宏：`GPU`
- 大写宏：`INVALID`
- 大写宏：`LPT`
- 大写宏：`LPTE`
- 大写宏：`MMU`
- 大写宏：`NULL`
- 大写宏：`NVKM_VMM_PDE_SPARSE`
- 大写宏：`PDE`
- 大写宏：`PGD`
- 大写宏：`PGT`
- 大写宏：`PTE`
- 大写宏：`SPT`
- 大写宏：`SPTE`
- 大写宏：`UNKNOWN`
- 大写宏：`UNMAPPED`
- 大写宏：`VMM_TRACE`
- 外部类型：`As`
- 外部类型：`Destroy`
- 外部类型：`Determine`
- 外部类型：`Drop`
- 外部类型：`Dual`
- 外部类型：`GPUs`
- 外部类型：`LPTEs`
- 外部类型：`Need`
- 外部类型：`PDEs`
- 外部类型：`PDs`
- 外部类型：`PTEs`
- 外部类型：`PTs`
- 外部类型：`Recurse`
- 外部类型：`SPTEs`
- 外部类型：`Skip`
- 外部类型：`Sparse`
- 外部类型：`Special`
- 外部类型：`Take`
- 外部类型：`Tesla`
- 外部类型：`The`
- 外部类型：`Transition`
- 外部类型：`We`
- 外部类型：`nvkm_mmu_pt`
- 外部类型：`nvkm_vmm`
- 外部类型：`nvkm_vmm_desc`
- 外部类型：`nvkm_vmm_desc_func`
- 外部类型：`nvkm_vmm_page`
- 外部类型：`nvkm_vmm_pt`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-d82caf4cf3` → 本草稿移入 `cases/defect/auto-linux-d82caf4cf3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
