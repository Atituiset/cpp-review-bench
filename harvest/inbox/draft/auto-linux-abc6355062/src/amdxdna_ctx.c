// AUTO-DRAFT from torvalds/linux PR #4282ca8931bb8199f569bb2bb46752b22b6b31f4
	if (ret)
		goto put_fence;
  // <<< BUG ANCHOR
	/*
	 * The amdxdna_hwctx_destroy_rcu() will release hwctx and associated
	 * resource after synchronize_srcu(). The submitted jobs should be
	 * handled by the queue, for example DRM scheduler, in device layer.
	 * For here we can unlock SRCU.
	 */
	srcu_read_unlock(&client->hwctx_srcu, idx);
	trace_amdxdna_debug_point(hwctx->name, *seq, "job pushed");

	return 0;
