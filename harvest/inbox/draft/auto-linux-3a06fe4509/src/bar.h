// AUTO-DRAFT from torvalds/linux PR #d74658b96e25068f71203c4be3d2c2c827f8b10c
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>

struct nvkm_bar {
	const struct nvkm_bar_func *func;
	struct nvkm_subdev subdev;

	spinlock_t lock;
	bool bar2;

	void __iomem *flushBAR2PhysMode;
	struct nvkm_memory *flushFBZero;
	void __iomem *flushBAR2;

	/* whether the BAR supports to be ioremapped WC or should be uncached */
	bool iomap_uncached;
};
/* …（同文件无关代码省略）… */
int gm107_bar_new(struct nvkm_device *, enum nvkm_subdev_type, int inst, struct nvkm_bar **);
int gm20b_bar_new(struct nvkm_device *, enum nvkm_subdev_type, int inst, struct nvkm_bar **);
int tu102_bar_new(struct nvkm_device *, enum nvkm_subdev_type, int inst, struct nvkm_bar **);
#endif
