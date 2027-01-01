// AUTO-DRAFT from torvalds/linux PR #3cdc1429d35b9986c28708010e7d5f432b37286f
#define DPCD_MCA_LSPCON_HDR_STATUS	0x70003
#define DPCD_PARADE_LSPCON_HDR_STATUS	0x00511
/* …（同文件无关代码省略）… */
static u32 get_hdr_status_reg(struct intel_lspcon *lspcon)
{
	if (lspcon->vendor == LSPCON_VENDOR_MCA)
		return DPCD_MCA_LSPCON_HDR_STATUS;
	else
		return DPCD_PARADE_LSPCON_HDR_STATUS;
}
/* …（同文件无关代码省略）… */
	u8 hdr_caps;
	int ret;

	ret = drm_dp_dpcd_read_byte(&intel_dp->aux, get_hdr_status_reg(lspcon), &hdr_caps);
	if (ret < 0) {
		drm_dbg_kms(display->drm, "HDR capability detection failed (%pe)\n",
