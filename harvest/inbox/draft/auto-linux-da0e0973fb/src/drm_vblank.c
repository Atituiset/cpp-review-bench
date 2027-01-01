// AUTO-DRAFT from torvalds/linux PR #37f23d0c103e4c7baf8f1667e5e66150bbad4e5f
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <time.h>
  // <<< BUG ANCHOR
static struct drm_vblank_crtc *
drm_vblank_crtc(struct drm_device *dev, unsigned int pipe)
{
	return &dev->vblank[pipe];
}
/* …（同文件无关代码省略）… */
static u32 drm_max_vblank_count(struct drm_device *dev, unsigned int pipe)
{
	struct drm_vblank_crtc *vblank = drm_vblank_crtc(dev, pipe);

	return vblank->max_vblank_count ?: dev->max_vblank_count;
}
/* …（同文件无关代码省略）… */
	ktime_t t_vblank;
	struct drm_vblank_crtc *vblank;
	int framedur_ns;
	u64 diff_ns;
	u32 cur_vblank, diff = 1;
	u32 max_vblank_count = drm_max_vblank_count(dev, pipe);

/* …（同文件无关代码省略）… */
					 &t_vblank, false);

	diff_ns = ktime_to_ns(ktime_sub(t_vblank, vblank->time));
	if (framedur_ns)
		diff = DIV_ROUND_CLOSEST_ULL(diff_ns, framedur_ns);


	drm_dbg_vbl(dev,
