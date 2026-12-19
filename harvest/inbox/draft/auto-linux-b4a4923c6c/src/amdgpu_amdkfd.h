// AUTO-DRAFT from torvalds/linux PR #f6f7e492a5adfe3b17e20a2baf178e4472de3cb6
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdint.h>

/* KFD Memory Eviction */
struct amdgpu_amdkfd_fence {
	struct dma_fence base;
	struct mm_struct *mm;
	spinlock_t lock;
	char timeline_name[TASK_COMM_LEN];
	uint16_t context_id;
/* …（同文件无关代码省略）… */

struct amdgpu_amdkfd_fence *amdgpu_amdkfd_fence_create(u64 context,
				struct mm_struct *mm,
				u16 context_id);

int amdgpu_amdkfd_drm_client_create(struct amdgpu_device *adev);
/* …（同文件无关代码省略）… */
void amdgpu_amdkfd_account_vram_pin(struct amdgpu_bo *bo, int xcp_id);
void amdgpu_amdkfd_account_vram_unpin(struct amdgpu_bo *bo, int xcp_id);
void amdgpu_amdkfd_reserve_system_mem(uint64_t size);
#else
static inline
void amdgpu_amdkfd_gpuvm_init_mem_limits(void)
/* …（同文件无关代码省略）… */
static inline
void amdgpu_amdkfd_account_vram_pin(struct amdgpu_bo *bo, int xcp_id)
{
}
/* …（同文件无关代码省略）… */
static inline
void amdgpu_amdkfd_account_vram_unpin(struct amdgpu_bo *bo, int xcp_id)
{
}
#endif

#if IS_ENABLED(CONFIG_HSA_AMD_SVM)
