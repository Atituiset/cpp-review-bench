// AUTO-DRAFT from torvalds/linux PR #27064dd5c62946ebb7a434952cbb8168744f2896
}
  // <<< BUG ANCHOR
static struct tsm_report_ops sev_tsm_report_ops = {
	.name = KBUILD_MODNAME,
	.report_new = sev_report_new,
	.report_attr_visible = sev_report_attr_visible,
	.report_bin_attr_visible = sev_report_bin_attr_visible,
