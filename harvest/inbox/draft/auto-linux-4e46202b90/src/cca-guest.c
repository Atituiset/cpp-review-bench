// AUTO-DRAFT from torvalds/linux PR #27064dd5c62946ebb7a434952cbb8168744f2896
}
  // <<< BUG ANCHOR
static const struct tsm_report_ops arm_cca_tsm_report_ops = {
	.name = KBUILD_MODNAME,
	.report_new = arm_cca_report_new,
};
