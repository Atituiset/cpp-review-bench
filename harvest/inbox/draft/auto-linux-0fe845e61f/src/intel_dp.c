// AUTO-DRAFT from torvalds/linux PR #211c637f587463fc36ceef58dbb5f204ce0317f5
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <time.h>
  // <<< BUG ANCHOR
#include "intel_display_wa.h"
#include "intel_dp.h"
#include "intel_dp_aux.h"
#include "intel_dp_hdcp.h"
#include "intel_dp_link_caps.h"
#include "intel_dp_link_training.h"
/* …（同文件无关代码省略）… */
#define DP_DSC_FEC_OVERHEAD_FACTOR		1028530
/* …（同文件无关代码省略）… */
int intel_dp_bw_fec_overhead(bool fec_enabled)
{
	/*
	 * TODO: Calculate the actual overhead for a given mode.
	 * The hard-coded 1/0.972261=2.853% overhead factor
	 * corresponds (for instance) to the 8b/10b DP FEC 2.4% +
	 * 0.453% DSC overhead. This is enough for a 3840 width mode,
	 * which has a DSC overhead of up to ~0.2%, but may not be
	 * enough for a 1024 width mode where this is ~0.8% (on a 4
	 * lane DP link, with 2 DSC slices and 8 bpp color depth).
	 */
	return fec_enabled ? DP_DSC_FEC_OVERHEAD_FACTOR : 1000000;
}
/* …（同文件无关代码省略）… */
static bool has_seamless_m_n(struct intel_connector *connector)
{
	struct intel_display *display = to_intel_display(connector);

	/*
	 * Seamless M/N reprogramming only implemented
	 * for BDW+ double buffered M/N registers so far.
	 */
	return HAS_DOUBLE_BUFFERED_M_N(display) &&
		intel_panel_drrs_type(connector) == DRRS_TYPE_SEAMLESS;
}
/* …（同文件无关代码省略）… */
static void intel_dp_compute_vsc_colorimetry(const struct intel_crtc_state *crtc_state,
					     const struct drm_connector_state *conn_state,
					     struct drm_dp_vsc_sdp *vsc)
{
	struct intel_display *display = to_intel_display(crtc_state);

	if (crtc_state->has_panel_replay) {
		/*
		 * Prepare VSC Header for SU as per DP 2.0 spec, Table 2-223
		 * VSC SDP supporting 3D stereo, Panel Replay, and Pixel
		 * Encoding/Colorimetry Format indication.
		 */
		vsc->revision = 0x7;
	} else {
		/*
		 * Prepare VSC Header for SU as per DP 1.4 spec, Table 2-118
		 * VSC SDP supporting 3D stereo, PSR2, and Pixel Encoding/
		 * Colorimetry Format indication.
		 */
		vsc->revision = 0x5;
	}

	vsc->length = 0x13;

	/* DP 1.4a spec, Table 2-120 */
	switch (crtc_state->output_format) {
	case INTEL_OUTPUT_FORMAT_YCBCR444:
		vsc->pixelformat = DP_PIXELFORMAT_YUV444;
		break;
	case INTEL_OUTPUT_FORMAT_YCBCR420:
		vsc->pixelformat = DP_PIXELFORMAT_YUV420;
		break;
	case INTEL_OUTPUT_FORMAT_RGB:
	default:
		vsc->pixelformat = DP_PIXELFORMAT_RGB;
	}

	switch (conn_state->colorspace) {
	case DRM_MODE_COLORIMETRY_BT709_YCC:
		vsc->colorimetry = DP_COLORIMETRY_BT709_YCC;
		break;
	case DRM_MODE_COLORIMETRY_XVYCC_601:
		vsc->colorimetry = DP_COLORIMETRY_XVYCC_601;
		break;
	case DRM_MODE_COLORIMETRY_XVYCC_709:
		vsc->colorimetry = DP_COLORIMETRY_XVYCC_709;
		break;
	case DRM_MODE_COLORIMETRY_SYCC_601:
		vsc->colorimetry = DP_COLORIMETRY_SYCC_601;
		break;
	case DRM_MODE_COLORIMETRY_OPYCC_601:
		vsc->colorimetry = DP_COLORIMETRY_OPYCC_601;
		break;
	case DRM_MODE_COLORIMETRY_BT2020_CYCC:
		vsc->colorimetry = DP_COLORIMETRY_BT2020_CYCC;
		break;
	case DRM_MODE_COLORIMETRY_BT2020_RGB:
		vsc->colorimetry = DP_COLORIMETRY_BT2020_RGB;
		break;
	case DRM_MODE_COLORIMETRY_BT2020_YCC:
		vsc->colorimetry = DP_COLORIMETRY_BT2020_YCC;
		break;
	case DRM_MODE_COLORIMETRY_DCI_P3_RGB_D65:
	case DRM_MODE_COLORIMETRY_DCI_P3_RGB_THEATER:
		vsc->colorimetry = DP_COLORIMETRY_DCI_P3_RGB;
		break;
	default:
		/*
		 * RGB->YCBCR color conversion uses the BT.709
		 * color space.
		 */
		if (crtc_state->output_format == INTEL_OUTPUT_FORMAT_YCBCR420)
			vsc->colorimetry = DP_COLORIMETRY_BT709_YCC;
		else
			vsc->colorimetry = DP_COLORIMETRY_DEFAULT;
		break;
	}

	vsc->bpc = crtc_state->pipe_bpp / 3;

	/* only RGB pixelformat supports 6 bpc */
	drm_WARN_ON(display->drm,
		    vsc->bpc == 6 && vsc->pixelformat != DP_PIXELFORMAT_RGB);

	/* All YCbCr formats are always limited range. */
	if (vsc->pixelformat == DP_PIXELFORMAT_RGB)
		vsc->dynamic_range = crtc_state->limited_color_range ?
			DP_DYNAMIC_RANGE_CTA : DP_DYNAMIC_RANGE_VESA;
	else
		vsc->dynamic_range = DP_DYNAMIC_RANGE_CTA;

	vsc->content_type = DP_CONTENT_TYPE_NOT_DEFINED;
}
/* …（同文件无关代码省略）… */
static bool intel_dp_needs_as_sdp(struct intel_dp *intel_dp,
				  struct intel_crtc_state *crtc_state)
{
	if (!intel_dp->as_sdp_v2_supported)
		return false;

	/*
	 * #TODO: Add AS SDP v1 support for PCONs (DP branch devices).
	 */
	if (drm_dp_is_branch(intel_dp->dpcd))
		return false;

	if (intel_psr_needs_alpm_aux_less(intel_dp, crtc_state) &&
	    !intel_psr_pr_async_video_timing_supported(intel_dp))
		return true;

	return intel_vrr_possible(crtc_state);
}
/* …（同文件无关代码省略）… */
static void intel_dp_compute_as_sdp(struct intel_dp *intel_dp,
				    struct intel_crtc_state *crtc_state)
{
	struct drm_dp_as_sdp *as_sdp = &crtc_state->infoframes.as_sdp;
	const struct drm_display_mode *adjusted_mode =
		&crtc_state->hw.adjusted_mode;
	struct intel_crtc *crtc = to_intel_crtc(crtc_state->uapi.crtc);

	/*
	 * #FIXME: SDP/infoframe updates aren’t truly atomic, and with the new
	 * cdclk->tc clock crossing we may transiently send a corrupted packet
	 * if the update lands mid‑transmission.
	 */
	if (!intel_dp_needs_as_sdp(intel_dp, crtc_state))
		return;

	crtc_state->infoframes.enable |= intel_hdmi_infoframe_enable(DP_SDP_ADAPTIVE_SYNC);

	as_sdp->sdp_type = DP_SDP_ADAPTIVE_SYNC;
	as_sdp->length = 0x9;
	as_sdp->duration_incr_ms = 0;
	as_sdp->revision = 0x2;
	as_sdp->vtotal = intel_vrr_vmin_vtotal(crtc_state);

	if (crtc_state->vrr.cmrr.enable) {
		as_sdp->mode = DP_AS_SDP_FAVT_TRR_REACHED;
		as_sdp->target_rr = drm_mode_vrefresh(adjusted_mode);

		if (crtc->force_cmrr.denominator == 1001)
			as_sdp->target_rr_divider = true;
		else
			as_sdp->target_rr_divider = false;
	} else if (crtc_state->vrr.enable) {
		as_sdp->mode = DP_AS_SDP_AVT_DYNAMIC_VTOTAL;
	} else {
		as_sdp->mode = DP_AS_SDP_AVT_FIXED_VTOTAL;
	}

	/*
	 * For Panel Replay with Async Video Timing support, the source can
	 * disable sending the AS SDP during PR Active state. In that case,
	 * the sink needs the coasting vtotal value to maintain the refresh
	 * rate. The HW only samples this on PR_ALPM_CTL[AS SDP Transmission
	 * in Active Disable], which we never program, so providing the value
	 * unconditionally when the sink advertises the capability is safe.
	 *
	 * #TODO:
	 * If we ever advertise support for coasting at other refresh targets,
	 * this logic could be revisited. For now, use the minimum refresh rate
	 * as the only safe coasting value.
	 */
	if (intel_psr_pr_async_video_timing_supported(intel_dp))
		as_sdp->coasting_vtotal = crtc_state->vrr.vmax;
}
/* …（同文件无关代码省略）… */
static void intel_dp_compute_vsc_sdp(struct intel_dp *intel_dp,
				     struct intel_crtc_state *crtc_state,
				     const struct drm_connector_state *conn_state)
{
	struct drm_dp_vsc_sdp *vsc;

	if (!intel_dp_needs_vsc_colorimetry(crtc_state, conn_state) &&
	    !crtc_state->has_psr)
		return;

	vsc = &crtc_state->infoframes.vsc;

	crtc_state->infoframes.enable |= intel_hdmi_infoframe_enable(DP_SDP_VSC);
	vsc->sdp_type = DP_SDP_VSC;

	if (intel_dp_needs_vsc_colorimetry(crtc_state, conn_state)) {
		intel_dp_compute_vsc_colorimetry(crtc_state, conn_state,
						 vsc);
	} else if (crtc_state->has_panel_replay) {
		/*
		 * [Panel Replay without colorimetry info]
		 * Prepare VSC Header for SU as per DP 2.0 spec, Table 2-223
		 * VSC SDP supporting 3D stereo + Panel Replay.
		 */
		vsc->revision = 0x6;
		vsc->length = 0x10;
	} else if (crtc_state->has_sel_update) {
		/*
		 * [PSR2 without colorimetry]
		 * Prepare VSC Header for SU as per eDP 1.4 spec, Table 6-11
		 * 3D stereo + PSR/PSR2 + Y-coordinate.
		 */
		vsc->revision = 0x4;
		vsc->length = 0xe;
	} else {
		/*
		 * [PSR1]
		 * Prepare VSC Header for SU as per DP 1.4 spec, Table 2-118
		 * VSC SDP supporting 3D stereo + PSR (applies to eDP v1.3 or
		 * higher).
		 */
		vsc->revision = 0x2;
		vsc->length = 0x8;
	}
}
/* …（同文件无关代码省略）… */
static void
intel_dp_compute_hdr_metadata_infoframe_sdp(struct intel_dp *intel_dp,
					    struct intel_crtc_state *crtc_state,
					    const struct drm_connector_state *conn_state)
{
	struct intel_display *display = to_intel_display(intel_dp);
	int ret;
	struct hdmi_drm_infoframe *drm_infoframe = &crtc_state->infoframes.drm.drm;

	if (!conn_state->hdr_output_metadata)
		return;

	ret = drm_hdmi_infoframe_set_hdr_metadata(drm_infoframe, conn_state);

	if (ret) {
		drm_dbg_kms(display->drm,
			    "couldn't set HDR metadata in infoframe\n");
		return;
	}

	crtc_state->infoframes.enable |=
		intel_hdmi_infoframe_enable(HDMI_PACKET_TYPE_GAMUT_METADATA);
}
/* …（同文件无关代码省略）… */
static bool can_enable_drrs(struct intel_connector *connector,
			    const struct intel_crtc_state *pipe_config,
			    const struct drm_display_mode *downclock_mode)
{
	struct intel_display *display = to_intel_display(connector);

	if (pipe_config->vrr.enable)
		return false;

	if (pipe_config->dp_m_n.bypass_m_n_ratio_limit)
		return false;

	/*
	 * DRRS and PSR can't be enable together, so giving preference to PSR
	 * as it allows more power-savings by complete shutting down display,
	 * so to guarantee this, intel_drrs_compute_config() must be called
	 * after intel_psr_compute_config().
	 */
	if (pipe_config->has_psr)
		return false;

	/* FIXME missing FDI M2/N2 etc. */
	if (pipe_config->has_pch_encoder)
		return false;

	if (!intel_cpu_transcoder_has_drrs(display, pipe_config->cpu_transcoder))
		return false;

	return downclock_mode &&
		intel_panel_drrs_type(connector) == DRRS_TYPE_SEAMLESS;
}
/* …（同文件无关代码省略）… */
static void
intel_dp_drrs_compute_config(struct intel_connector *connector,
			     struct intel_crtc_state *pipe_config,
			     int link_bpp_x16)
{
	struct intel_display *display = to_intel_display(connector);
	const struct drm_display_mode *downclock_mode =
		intel_panel_downclock_mode(connector, &pipe_config->hw.adjusted_mode);
	int pixel_clock;

	/*
	 * FIXME all joined pipes share the same transcoder.
	 * Need to account for that when updating M/N live.
	 */
	if (has_seamless_m_n(connector) && !pipe_config->joiner_pipes &&
	    !pipe_config->dp_m_n.bypass_m_n_ratio_limit)
		pipe_config->update_m_n = true;

	if (!can_enable_drrs(connector, pipe_config, downclock_mode)) {
		if (intel_cpu_transcoder_has_m2_n2(display, pipe_config->cpu_transcoder))
			intel_zero_m_n(&pipe_config->dp_m2_n2);
		return;
	}

	if (display->platform.ironlake || display->platform.sandybridge ||
	    display->platform.ivybridge)
		pipe_config->msa_timing_delay = connector->panel.vbt.edp.drrs_msa_timing_delay;

	pipe_config->has_drrs = true;

	pixel_clock = downclock_mode->clock;
	if (pipe_config->splitter.enable)
		pixel_clock /= pipe_config->splitter.link_count;

	intel_link_compute_m_n(link_bpp_x16, pipe_config->lane_count, pixel_clock,
			       pipe_config->port_clock,
			       intel_dp_bw_fec_overhead(pipe_config->fec_enable),
			       &pipe_config->dp_m2_n2);

	/* FIXME: abstract this better */
	if (pipe_config->splitter.enable)
		pipe_config->dp_m2_n2.data_m *= pipe_config->splitter.link_count;
}
/* …（同文件无关代码省略）… */
	intel_dp_compute_as_sdp(intel_dp, pipe_config);
	intel_alpm_lobf_compute_config(intel_dp, pipe_config, conn_state);
	intel_dp_drrs_compute_config(connector, pipe_config, link_bpp_x16);
	intel_dp_compute_vsc_sdp(intel_dp, pipe_config, conn_state);
	intel_dp_compute_hdr_metadata_infoframe_sdp(intel_dp, pipe_config, conn_state);

	return intel_dp_tunnel_atomic_compute_stream_bw(state, intel_dp, connector,
/* …（同文件无关代码省略）… */
bool
intel_dp_needs_vsc_colorimetry(const struct intel_crtc_state *crtc_state,
			       const struct drm_connector_state *conn_state)
{
	struct intel_dp *intel_dp =
		enc_to_intel_dp(to_intel_encoder(conn_state->best_encoder));

	/*
	 * As per DP 1.4a spec section 2.2.4.3 [MSA Field for Indication
	 * of Color Encoding Format and Content Color Gamut], in order to
	 * send YCBCR 420 or HDR BT.2020 signals we should use DP VSC SDP.
	 * Only signal this when the sink advertises VSC SDP colorimetry
	 * support.
	 */
	if (!intel_dp->colorimetry_support)
		return false;

	if (crtc_state->output_format == INTEL_OUTPUT_FORMAT_YCBCR420)
		return true;

	switch (conn_state->colorspace) {
	case DRM_MODE_COLORIMETRY_SYCC_601:
	case DRM_MODE_COLORIMETRY_OPYCC_601:
	case DRM_MODE_COLORIMETRY_BT2020_YCC:
	case DRM_MODE_COLORIMETRY_BT2020_RGB:
	case DRM_MODE_COLORIMETRY_BT2020_CYCC:
		return true;
	default:
		break;
	}

	return false;
}
/* …（同文件无关代码省略）… */
bool
intel_dp_has_gamut_metadata_dip(struct intel_encoder *encoder)
{
	struct intel_display *display = to_intel_display(encoder);
	enum port port = encoder->port;

	if (intel_bios_encoder_is_lspcon(encoder->devdata))
		return false;

	if (DISPLAY_VER(display) >= 11)
		return true;

	if (port == PORT_A)
		return false;

	if (display->platform.haswell || display->platform.broadwell ||
	    DISPLAY_VER(display) >= 9)
		return true;

	return false;
}

static void
intel_dp_add_properties(struct intel_dp *intel_dp, struct drm_connector *_connector)
{
/* …（同文件无关代码省略）… */
		intel_attach_dp_colorspace_property(&connector->base);
	}

	if (intel_dp_has_gamut_metadata_dip(&dp_to_dig_port(intel_dp)->base))
		drm_connector_attach_hdr_output_metadata_property(&connector->base);

	if (HAS_VRR(display))
/* …（同文件无关代码省略）… */
}

static
int intel_dp_sdp_compute_config_late(struct intel_crtc_state *crtc_state)
{
	struct intel_display *display = to_intel_display(crtc_state);
	int guardband = intel_crtc_vblank_length(crtc_state);
	int min_sdp_guardband = intel_dp_sdp_min_guardband(crtc_state, false);

	if (guardband < min_sdp_guardband) {
		drm_dbg_kms(display->drm, "guardband %d < min sdp guardband %d\n",
/* …（同文件无关代码省略）… */

	intel_psr_compute_config_late(intel_dp, crtc_state);

	ret = intel_dp_sdp_compute_config_late(crtc_state);
	if (ret)
		return ret;

/* …（同文件无关代码省略）… */
static
int intel_dp_get_lines_for_cmn_sdp_tl(u32 type)
{
	u32 stagger_val;

	/*
	 * Since we are using default stagger values similar to the case
	 * where CMN SDP TL is not set, the different SDP transmission
	 * lines are:
	 * base : 2nd line of delayed vblank:
	 * GMP : 2 + GMP_STAGGER
	 * VSC_EXT: 2 + VSC_EXT_STAGGER
	 * VSC : 2
	 * PPS : 2 + PPS_STAGGER
	 *
	 * SDP Setup = 1 + MAX(GMP, VSC_EXT, VSC, PPS setup lines)
	 *
	 * For EMP_AS_SDP_TL guardband should be more than vrr.vsync_start.
	 */

	switch (type) {
	case DP_SDP_VSC_EXT_VESA:
	case DP_SDP_VSC_EXT_CEA:
		stagger_val = VSC_EXT_STAGGER_DEFAULT;
		break;
	case HDMI_PACKET_TYPE_GAMUT_METADATA:
		stagger_val = GMP_STAGGER_DEFAULT;
		break;
	case DP_SDP_PPS:
		stagger_val = PPS_STAGGER_DEFAULT;
		break;
	case DP_SDP_VSC:
		stagger_val = 0;
		break;
	default:
		return 0;
	}

	return 1 + 2 + stagger_val;
}
/* …（同文件无关代码省略）… */
static
int intel_dp_get_lines_for_sdp(const struct intel_crtc_state *crtc_state, u32 type)
{
	struct intel_display *display = to_intel_display(crtc_state);

	if (type == DP_SDP_ADAPTIVE_SYNC)
		return crtc_state->vrr.vsync_start + 1;

	if (HAS_COMMON_SDP_TL(display))
		return intel_dp_get_lines_for_cmn_sdp_tl(type);

	switch (type) {
	case DP_SDP_VSC_EXT_VESA:
	case DP_SDP_VSC_EXT_CEA:
		return 10;
	case HDMI_PACKET_TYPE_GAMUT_METADATA:
		return 8;
	case DP_SDP_PPS:
		return 7;
	case DP_SDP_VSC:
		return 3;
	default:
		break;
	}

	return 0;
}
/* …（同文件无关代码省略）… */
int intel_dp_sdp_min_guardband(const struct intel_crtc_state *crtc_state,
			       bool assume_all_enabled)
{
	int sdp_guardband = 0;

	if (assume_all_enabled ||
	    crtc_state->infoframes.enable &
	    intel_hdmi_infoframe_enable(HDMI_PACKET_TYPE_GAMUT_METADATA))
		sdp_guardband = max(sdp_guardband,
				    intel_dp_get_lines_for_sdp(crtc_state,
							       HDMI_PACKET_TYPE_GAMUT_METADATA));

	if (assume_all_enabled ||
	    crtc_state->dsc.compression_enable)
		sdp_guardband = max(sdp_guardband,
				    intel_dp_get_lines_for_sdp(crtc_state, DP_SDP_PPS));

	if (crtc_state->infoframes.enable &
	    intel_hdmi_infoframe_enable(DP_SDP_ADAPTIVE_SYNC))
		sdp_guardband = max(sdp_guardband,
				    intel_dp_get_lines_for_sdp(crtc_state, DP_SDP_ADAPTIVE_SYNC));

	if (crtc_state->infoframes.enable &
	    intel_hdmi_infoframe_enable(DP_SDP_VSC))
		sdp_guardband = max(sdp_guardband,
				    intel_dp_get_lines_for_sdp(crtc_state, DP_SDP_VSC));

	return sdp_guardband;
}
