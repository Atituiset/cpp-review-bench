# auto-linux-b4a4923c6c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#f6f7e492a5adfe3b17e20a2baf178e4472de3cb6](https://github.com/torvalds/linux/commit/f6f7e492a5adfe3b17e20a2baf178e4472de3cb6) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f6f7e492a5adfe3b17e20a2baf178e4472de3cb6 (https://github.com/torvalds/linux/commit/f6f7e492a5adfe3b17e20a2baf178e4472de3cb6)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f6f7e492a5adfe3b17e20a2baf178e4472de3cb6 Merge tag 'drm-fixes-2026-12-19' of https://gitlab.freedesktop.org/drm/kernel :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -102,7 +102,10 @@ struct kgd_mem {
 /* KFD Memory Eviction */
 struct amdgpu_amdkfd_fence {
 	struct dma_fence base;
+	/* mm of the task that acquired the VM, for amdkfd_fence_check_mm() */
 	struct mm_struct *mm;
+	/* mm the KFD context was created with, the eviction lookup key */
+	struct mm_struct *process_mm;
 	spinlock_t lock;
 	char timeline_name[TASK_COMM_LEN];
 	uint16_t context_id;
@@ -199,6 +202,7 @@ int amdgpu_queue_mask_bit_to_set_resource_bit(struct amdgpu_device *adev,
 
 struct amdgpu_amdkfd_fence *amdgpu_amdkfd_fence_create(u64 context,
 				struct mm_struct *mm,
+				struct mm_struct *process_mm,
 				u16 context_id);
 
 int amdgpu_amdkfd_drm_client_create(struct amdgpu_device *adev);
@@ -400,6 +404,7 @@ void amdgpu_amdkfd_release_notify(struct amdgpu_bo *bo);
 void amdgpu_amdkfd_account_vram_pin(struct amdgpu_bo *bo, int xcp_id);
 void amdgpu_amdkfd_account_vram_unpin(struct amdgpu_bo *bo, int xcp_id);
 void amdgpu_amdkfd_reserve_system_mem(uint64_t size);
+u64 amdgpu_amdkfd_system_mem_limit(void);
 #else
 static inline
 void amdgpu_amdkfd_gpuvm_init_mem_limits(void)
@@ -426,6 +431,11 @@ static inline
 void amdgpu_amdkfd_account_vram_unpin(struct amdgpu_bo *bo, int xcp_id)
 {
 }
+
+static inline u64 amdgpu_amdkfd_system_mem_limit(void)
+{
+	return U64_MAX;
+}
 #endif
 
 #if IS_ENABLED(CONFIG_HSA_AMD_SVM)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`amdgpu_amdkfd_account_vram_pin`
- 外部函数：`amdgpu_amdkfd_drm_client_create`
- 外部函数：`amdgpu_amdkfd_fence_create`
- 外部函数：`amdgpu_amdkfd_reserve_system_mem`
- 大写宏：`CONFIG_HSA_AMD_SVM`
- 大写宏：`IS_ENABLED`
- 大写宏：`KFD`
- 大写宏：`TASK_COMM_LEN`
- 外部类型：`Eviction`
- 外部类型：`Memory`
- 外部类型：`amdgpu_bo`
- 外部类型：`amdgpu_device`
- 外部类型：`dma_fence`
- 外部类型：`mm_struct`
- 外部类型：`spinlock_t`
- 外部类型：`uint16_t`
- 外部类型：`uint64_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-b4a4923c6c` → 本草稿移入 `cases/defect/auto-linux-b4a4923c6c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
