// AUTO-DRAFT from torvalds/linux PR #a4e3ddc683aed1e464b607defe73a0b4c69ec531
  // <<< BUG ANCHOR
static void i915_vma_free(struct i915_vma *vma)
{
	return kmem_cache_free(slab_vmas, vma);
}

#if IS_ENABLED(CONFIG_DRM_I915_ERRLOG_GEM) && IS_ENABLED(CONFIG_DRM_DEBUG_MM)
