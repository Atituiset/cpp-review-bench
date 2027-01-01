# auto-linux-0fe845e61f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#211c637f587463fc36ceef58dbb5f204ce0317f5](https://github.com/torvalds/linux/commit/211c637f587463fc36ceef58dbb5f204ce0317f5) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 153 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #211c637f587463fc36ceef58dbb5f204ce0317f5 (https://github.com/torvalds/linux/commit/211c637f587463fc36ceef58dbb5f204ce0317f5)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 7187；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 211c637f587463fc36ceef58dbb5f204ce0317f5 Merge tag 'drm-next-2027-01-01' of https://gitlab.freedesktop.org/drm/kernel :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -73,6 +73,7 @@
 #include "intel_display_wa.h"
 #include "intel_dp.h"
 #include "intel_dp_aux.h"
+#include "intel_dp_aux_backlight.h"
 #include "intel_dp_hdcp.h"
 #include "intel_dp_link_caps.h"
 #include "intel_dp_link_training.h"
@@ -3438,9 +3439,17 @@ intel_dp_compute_hdr_metadata_infoframe_sdp(struct intel_dp *intel_dp,
 					    const struct drm_connector_state *conn_state)
 {
 	struct intel_display *display = to_intel_display(intel_dp);
+	struct intel_encoder *encoder = &dp_to_dig_port(intel_dp)->base;
 	int ret;
 	struct hdmi_drm_infoframe *drm_infoframe = &crtc_state->infoframes.drm.drm;
 
+	/*
+	 * Without a gamut metadata DIP there is nothing to program here; on
+	 * pre-ICL eDP the metadata goes through the AUX HDR interface instead.
+	 */
+	if (!intel_dp_has_gamut_metadata_dip(encoder))
+		return;
+
 	if (!conn_state->hdr_output_metadata)
 		return;
 
@@ -3863,7 +3872,6 @@ intel_dp_compute_config(struct intel_atomic_state *state,
 	intel_dp_compute_as_sdp(intel_dp, pipe_config);
 	intel_alpm_lobf_compute_config(intel_dp, pipe_config, conn_state);
 	intel_dp_drrs_compute_config(connector, pipe_config, link_bpp_x16);
-	intel_dp_compute_vsc_sdp(intel_dp, pipe_config, conn_state);
 	intel_dp_compute_hdr_metadata_infoframe_sdp(intel_dp, pipe_config, conn_state);
 
 	return intel_dp_tunnel_atomic_compute_stream_bw(state, intel_dp, connector,
@@ -7184,9 +7192,6 @@ intel_dp_has_gamut_metadata_dip(struct intel_encoder *encoder)
 	struct intel_display *display = to_intel_display(encoder);
 	enum port port = encoder->port;
 
-	if (intel_bios_encoder_is_lspcon(encoder->devdata))
-		return false;
-
 	if (DISPLAY_VER(display) >= 11)
 		return true;
 
@@ -7200,6 +7205,24 @@ intel_dp_has_gamut_metadata_dip(struct intel_encoder *encoder)
 	return false;
 }
 
+static bool intel_dp_hdr_metadata_supported(struct intel_dp *intel_dp,
+					    struct intel_connector *connector)
+{
+	struct intel_encoder *encoder = &dp_to_dig_port(intel_dp)->base;
+
+	/* LSPCON attaches the property itself in intel_dp_connector_register() */
+	if (intel_bios_encoder_is_lspcon(encoder->devdata))
+		return false;
+
+	if (intel_dp_has_gamut_metadata_dip(encoder))
+		return true;
+
+	/* Pre-ICL eDP programs the metadata via the AUX HDR interface */
+	return intel_dp_is_edp(intel_dp) &&
+	       intel_dp_aux_is_hdr_backlight(connector) &&
+	       connector->panel.backlight.edp.intel_cap.supports_2084_decode;
+}
+
 static void
 intel_dp_add_properties(struct intel_dp *intel_dp, struct drm_connector *_connector)
 {
@@ -7227,7 +7250,7 @@ intel_dp_add_properties(struct intel_dp *intel_dp, struct drm_connector *_connec
 		intel_attach_dp_colorspace_property(&connector->base);
 	}
 
-	if (intel_dp_has_gamut_metadata_dip(&dp_to_dig_port(intel_dp)->base))
+	if (intel_dp_hdr_metadata_supported(intel_dp, connector))
 		drm_connector_attach_hdr_output_metadata_property(&connector->base);
 
 	if (HAS_VRR(display))
@@ -7612,11 +7635,17 @@ void intel_dp_mst_resume(struct intel_display *display)
 }
 
 static
-int intel_dp_sdp_compute_config_late(struct intel_crtc_state *crtc_state)
+int intel_dp_sdp_compute_config_late(struct intel_dp *intel_dp,
+				     struct intel_crtc_state *crtc_state,
+				     struct drm_connector_state *conn_state)
 {
 	struct intel_display *display = to_intel_display(crtc_state);
 	int guardband = intel_crtc_vblank_length(crtc_state);
-	int min_sdp_guardband = intel_dp_sdp_min_guardband(crtc_state, false);
+	int min_sdp_guardband;
+
+	intel_dp_compute_vsc_sdp(intel_dp, crtc_state, conn_state);
+
+	min_sdp_guardband = intel_dp_sdp_min_guardband(crtc_state, false);
 
 	if (guardband < min_sdp_guardband) {
 		drm_dbg_kms(display->drm, "guardband %d < min sdp guardband %d\n",
@@ -7638,7 +7667,7 @@ int intel_dp_compute_config_late(struct intel_encoder *encoder,
 
 	intel_psr_compute_config_late(intel_dp, crtc_state);
 
-	ret = intel_dp_sdp_compute_config_late(crtc_state);
+	ret = intel_dp_sdp_compute_config_late(intel_dp, crtc_state, conn_state);
 	
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`corresponds`
- 外部函数：`dp_to_dig_port`
- 外部函数：`drm_WARN_ON`
- 外部函数：`drm_connector_attach_hdr_output_metadata_property`
- 外部函数：`drm_dbg_kms`
- 外部函数：`drm_dp_is_branch`
- 外部函数：`drm_hdmi_infoframe_set_hdr_metadata`
- 外部函数：`drm_mode_vrefresh`
- 外部函数：`enc_to_intel_dp`
- 外部函数：`intel_alpm_lobf_compute_config`
- 外部函数：`intel_attach_dp_colorspace_property`
- 外部函数：`intel_bios_encoder_is_lspcon`
- 外部函数：`intel_cpu_transcoder_has_drrs`
- 外部函数：`intel_cpu_transcoder_has_m2_n2`
- 外部函数：`intel_crtc_vblank_length`
- 外部函数：`intel_dp_needs_vsc_colorimetry`
- 外部函数：`intel_drrs_compute_config`
- 外部函数：`intel_hdmi_infoframe_enable`
- 外部函数：`intel_link_compute_m_n`
- 外部函数：`intel_panel_downclock_mode`
- 外部函数：`intel_panel_drrs_type`
- 外部函数：`intel_psr_compute_config`
- 外部函数：`intel_psr_compute_config_late`
- 外部函数：`intel_psr_needs_alpm_aux_less`
- 外部函数：`intel_psr_pr_async_video_timing_supported`
- 外部函数：`intel_vrr_possible`
- 外部函数：`intel_vrr_vmin_vtotal`
- 外部函数：`intel_zero_m_n`
- 外部函数：`max`
- 外部函数：`to_intel_crtc`
- 外部函数：`to_intel_display`
- 外部函数：`to_intel_encoder`
- 大写宏：`BDW`
- 大写宏：`CMN`
- 大写宏：`DISPLAY_VER`
- 大写宏：`DP_AS_SDP_AVT_DYNAMIC_VTOTAL`
- 大写宏：`DP_AS_SDP_AVT_FIXED_VTOTAL`
- 大写宏：`DP_AS_SDP_FAVT_TRR_REACHED`
- 大写宏：`DP_COLORIMETRY_BT2020_CYCC`
- 大写宏：`DP_COLORIMETRY_BT2020_RGB`
- 大写宏：`DP_COLORIMETRY_BT2020_YCC`
- 大写宏：`DP_COLORIMETRY_BT709_YCC`
- 大写宏：`DP_COLORIMETRY_DCI_P3_RGB`
- 大写宏：`DP_COLORIMETRY_DEFAULT`
- 大写宏：`DP_COLORIMETRY_OPYCC_601`
- 大写宏：`DP_COLORIMETRY_SYCC_601`
- 大写宏：`DP_COLORIMETRY_XVYCC_601`
- 大写宏：`DP_COLORIMETRY_XVYCC_709`
- 大写宏：`DP_CONTENT_TYPE_NOT_DEFINED`
- 大写宏：`DP_DYNAMIC_RANGE_CTA`
- 大写宏：`DP_DYNAMIC_RANGE_VESA`
- 大写宏：`DP_PIXELFORMAT_RGB`
- 大写宏：`DP_PIXELFORMAT_YUV420`
- 大写宏：`DP_PIXELFORMAT_YUV444`
- 大写宏：`DP_SDP_ADAPTIVE_SYNC`
- 大写宏：`DP_SDP_PPS`
- 大写宏：`DP_SDP_VSC`
- 大写宏：`DP_SDP_VSC_EXT_CEA`
- 大写宏：`DP_SDP_VSC_EXT_VESA`
- 大写宏：`DRM_MODE_COLORIMETRY_BT2020_CYCC`
- 大写宏：`DRM_MODE_COLORIMETRY_BT2020_RGB`
- 大写宏：`DRM_MODE_COLORIMETRY_BT2020_YCC`
- 大写宏：`DRM_MODE_COLORIMETRY_BT709_YCC`
- 大写宏：`DRM_MODE_COLORIMETRY_DCI_P3_RGB_D65`
- 大写宏：`DRM_MODE_COLORIMETRY_DCI_P3_RGB_THEATER`
- 大写宏：`DRM_MODE_COLORIMETRY_OPYCC_601`
- 大写宏：`DRM_MODE_COLORIMETRY_SYCC_601`
- 大写宏：`DRM_MODE_COLORIMETRY_XVYCC_601`
- 大写宏：`DRM_MODE_COLORIMETRY_XVYCC_709`
- 大写宏：`DRRS`
- 大写宏：`DRRS_TYPE_SEAMLESS`
- 大写宏：`DSC`
- 大写宏：`EMP_AS_SDP_TL`
- 大写宏：`FDI`
- 大写宏：`FEC`
- 大写宏：`FIXME`
- 大写宏：`GMP`
- 大写宏：`GMP_STAGGER`
- 大写宏：`GMP_STAGGER_DEFAULT`
- 大写宏：`HAS_COMMON_SDP_TL`
- 大写宏：`HAS_DOUBLE_BUFFERED_M_N`
- 大写宏：`HAS_VRR`
- 大写宏：`HDMI_PACKET_TYPE_GAMUT_METADATA`
- 大写宏：`HDR`
- 大写宏：`INTEL_OUTPUT_FORMAT_RGB`
- 大写宏：`INTEL_OUTPUT_FORMAT_YCBCR420`
- 大写宏：`INTEL_OUTPUT_FORMAT_YCBCR444`
- 大写宏：`MAX`
- 大写宏：`MSA`
- 大写宏：`PORT_A`
- 大写宏：`PPS`
- 大写宏：`PPS_STAGGER`
- 大写宏：`PPS_STAGGER_DEFAULT`
- 大写宏：`PR_ALPM_CTL`
- 大写宏：`PSR`
- 大写宏：`PSR1`
- 大写宏：`PSR2`
- 大写宏：`RGB`
- 大写宏：`SDP`
- 大写宏：`TODO`
- 大写宏：`VSC`
- 大写宏：`VSC_EXT`
- 大写宏：`VSC_EXT_STAGGER`
- 大写宏：`VSC_EXT_STAGGER_DEFAULT`
- 大写宏：`YCBCR`
- 外部类型：`Active`
- 外部类型：`Add`
- 外部类型：`All`
- 外部类型：`As`
- 外部类型：`Async`
- 外部类型：`Calculate`
- 外部类型：`Color`
- 外部类型：`Colorimetry`
- 外部类型：`Content`
- 外部类型：`Disable`
- 外部类型：`Encoding`
- 外部类型：`Field`
- 外部类型：`For`
- 外部类型：`Format`
- 外部类型：`Gamut`
- 外部类型：`Header`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Indication`
- 外部类型：`Need`
- 外部类型：`Only`
- 外部类型：`Panel`
- 外部类型：`Pixel`
- 外部类型：`Prepare`
- 外部类型：`Replay`
- 外部类型：`Seamless`
- 外部类型：`Setup`
- 外部类型：`Since`
- 外部类型：`Table`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Timing`
- 外部类型：`Transmission`
- 外部类型：`Video`
- 外部类型：`YCbCr`
- 外部类型：`drm_connector`
- 外部类型：`drm_connector_state`
- 外部类型：`drm_display_mode`
- 外部类型：`drm_dp_as_sdp`
- 外部类型：`drm_dp_vsc_sdp`
- 外部类型：`hdmi_drm_infoframe`
- 外部类型：`intel_connector`
- 外部类型：`intel_crtc`
- 外部类型：`intel_crtc_state`
- 外部类型：`intel_display`
- 外部类型：`intel_dp`
- 外部类型：`intel_encoder`
- 外部类型：`port`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-0fe845e61f` → 本草稿移入 `cases/defect/auto-linux-0fe845e61f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
