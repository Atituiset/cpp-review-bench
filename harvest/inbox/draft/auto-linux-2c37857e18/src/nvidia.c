// AUTO-DRAFT from torvalds/linux PR #c45b73cd9ffad7f15712c9bc735a967c8f14e7b8
return err;
}
  // <<< BUG ANCHOR
static struct fb_ops nvidia_fb_ops = {
	.owner          = THIS_MODULE,
	.fb_open        = nvidiafb_open,
	.fb_release     = nvidiafb_release,
	__FB_DEFAULT_IOMEM_OPS_RDWR,
	.fb_check_var   = nvidiafb_check_var,
	.fb_set_par     = nvidiafb_set_par,
	return 0;

err_out_iounmap_fb:
	arch_phys_wc_del(par->wc_cookie);
	fb_destroy_modelist(&info->modelist);
err_out_free_base1:
	NVTRACE_ENTER();

	nvidia_bl_exit(par);
	unregister_framebuffer(info);

	arch_phys_wc_del(par->wc_cookie);
	fb_destroy_modedb(info->monspecs.modedb);
	nvidia_delete_i2c_busses(par);
	kfree(info->pixmap.addr);
	framebuffer_release(info);
	NVTRACE_LEAVE();
}
