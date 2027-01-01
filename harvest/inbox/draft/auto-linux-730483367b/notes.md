# auto-linux-730483367b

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
| 外部依赖数（dep_count） | 1 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #211c637f587463fc36ceef58dbb5f204ce0317f5 (https://github.com/torvalds/linux/commit/211c637f587463fc36ceef58dbb5f204ce0317f5)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 144；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 211c637f587463fc36ceef58dbb5f204ce0317f5 Merge tag 'drm-next-2027-01-01' of https://gitlab.freedesktop.org/drm/kernel :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -39,6 +39,7 @@
 #include "intel_cdclk.h"
 #include "intel_display_core.h"
 #include "intel_display_types.h"
+#include "intel_dp_aux_backlight.h"
 #include "intel_dp_tunnel.h"
 #include "intel_fb.h"
 #include "intel_global_state.h"
@@ -141,10 +142,24 @@ int intel_digital_connector_atomic_check(struct drm_connector *conn,
 	    new_conn_state->base.picture_aspect_ratio != old_conn_state->base.picture_aspect_ratio ||
 	    new_conn_state->base.content_type != old_conn_state->base.content_type ||
 	    new_conn_state->base.scaling_mode != old_conn_state->base.scaling_mode ||
-	    new_conn_state->base.privacy_screen_sw_state != old_conn_state->base.privacy_screen_sw_state ||
-	    !drm_connector_atomic_hdr_metadata_equal(old_state, new_state))
+	    new_conn_state->base.privacy_screen_sw_state !=
+	    old_conn_state->base.privacy_screen_sw_state)
 		crtc_state->mode_changed = true;
 
+	if (!drm_connector_atomic_hdr_metadata_equal(old_state, new_state)) {
+		/*
+		 * The Intel AUX HDR interface sets up the PQ decode and the
+		 * segmented backlight as well, so the TCON has to be
+		 * reprogrammed even when nothing else changes. Force a full
+		 * modeset via connectors_changed so that
+		 * intel_dp_aux_hdr_enable_backlight() always runs.
+		 */
+		if (intel_dp_aux_is_hdr_backlight(to_intel_connector(conn)))
+			crtc_state->connectors_changed = true;
+		else
+			crtc_state->mode_changed = true;
+	}
+
 	return 0;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`drm_connector_atomic_hdr_metadata_equal`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-730483367b` → 本草稿移入 `cases/defect/auto-linux-730483367b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
