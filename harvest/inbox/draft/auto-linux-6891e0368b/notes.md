# auto-linux-6891e0368b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#007722b8211f7b34fdf21b1e6a9c32497633ea29](https://github.com/torvalds/linux/commit/007722b8211f7b34fdf21b1e6a9c32497633ea29) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 28 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #007722b8211f7b34fdf21b1e6a9c32497633ea29 (https://github.com/torvalds/linux/commit/007722b8211f7b34fdf21b1e6a9c32497633ea29)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 479；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 007722b8211f7b34fdf21b1e6a9c32497633ea29 Merge tag 'net-7.4-rc6' of git://git.kernel.org/pub/scm/linux/kernel/git/netdev/net :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -460,6 +460,25 @@ int zl3073x_chan_df_offset_set(struct zl3073x_dev *zldev, u8 ch, s64 offset)
 	return rc;
 }
 
+/**
+ * zl3073x_chan_tie_ready_wait - wait for the previous TIE write to complete
+ * @zldev: pointer to zl3073x device
+ *
+ * The TIE write operation is shared by all channels, and the device can take
+ * up to one second to complete it.
+ *
+ * Context: Caller must hold zldev->tie_lock.
+ * Return: 0 on success, <0 on error
+ */
+int zl3073x_chan_tie_ready_wait(struct zl3073x_dev *zldev)
+{
+	lockdep_assert_held(&zldev->tie_lock);
+
+	return zl3073x_poll_zero_u8(zldev, ZL_REG_DPLL_TIE_CTRL,
+				    ZL_DPLL_TIE_CTRL_OP,
+				    ZL_POLL_TIE_WR_TIMEOUT_US);
+}
+
 /**
  * zl3073x_chan_tie_write - adjust DPLL phase using TIE write
  * @zldev: pointer to zl3073x device
@@ -469,21 +488,16 @@ int zl3073x_chan_df_offset_set(struct zl3073x_dev *zldev, u8 ch, s64 offset)
  * Converts nanoseconds to TIE units (0.01 ps) and writes TIE data
  * to the specified channel.
  *
+ * Context: Caller must hold zldev->tie_lock and must have waited for the
+ * previous TIE write with zl3073x_chan_tie_ready_wait().
  * Return: 0 on success, <0 on error
  */
 int zl3073x_chan_tie_write(struct zl3073x_dev *zldev, u8 ch, s64 delta_ns)
 {
 	s64 tie_data;
 	int rc;
 
-	guard(mutex)(&zldev->tie_lock);
-
-	/* Wait for any previous TIE operation to complete */
-	rc = zl3073x_poll_zero_u8(zldev, ZL_REG_DPLL_TIE_CTRL,
-				  ZL_DPLL_TIE_CTRL_OP,
-				  ZL_POLL_TIE_WR_TIMEOUT_US);
-	if (rc)
-		return rc;
+	lockdep_assert_held(&zldev->tie_lock);
 
 	/* Convert ns to TIE units (0.01 ps = 10^-14 s) */
 	tie_data = delta_ns * 100000LL;
@@ -500,6 +514,25 @@ int zl3073x_chan_tie_write(struct zl3073x_dev *zldev, u8 ch, s64 delta_ns)
 				ZL_DPLL_TIE_CTRL_OP_WR);
 }
 
+/**
+ * zl3073x_chan_phase_step_ready_wait - wait for the previous phase step
+ * @zldev: pointer to zl3073x device
+ *
+ * The output phase step operation is shared by all channels, and the device
+ * can take seconds to complete it.
+ *
+ * Context: Caller must hold zldev->phase_step_lock.
+ * Return: 0 on success, <0 on error
+ */
+int zl3073x_chan_phase_step_ready_wait(struct zl3073x_dev *zldev)
+{
+	lockdep_assert_held(&zldev->phase_step_lock);
+
+	return zl3073x_poll_zero_u8(zldev, ZL_REG_OUTPUT_PHASE_STEP_CTRL,
+				    ZL_OUTPUT_PHASE_STEP_CTRL_OP,
+				    ZL_POLL_PHASE_STEP_TIMEOUT_US);
+}
+
 /**
  * zl3073x_chan_phase_step - execute one output phase step operation
  * @zldev: pointer to zl3073x device
@@ -511,6 +544,8 @@ int zl3073x_chan_tie_write(struct zl3073x_dev *zldev, u8 ch, s64 delta_ns)
  * All masked outputs must use synthesizers of the same frequency since
  * the step value is in synthesizer clock cycles.
  *
+ * Context: Caller must hold zldev->phase_step_lock and must have waited for
+ * the previous phase step with zl3073x_chan_phase_step_ready_wait().
  * Return: 0 on success, <0 on error
  */
 int zl3073x_chan_phase_step(struct zl3073x_dev *zldev, u8 ch,
@@ -520,14 +555,7 @@ int zl3073x_chan_phase_step(struct zl3073x_dev *zldev, u8 ch,
 	u8 ctrl;
 	int rc;
 
-	guard(mutex)(&zldev->phase_step_lock);
-
-	/* Wait for any previous phase step operation to complete */
-	rc = zl3073x_poll_zero_u8(zldev, ZL_REG_OUTPUT_PHASE_STEP_CTRL,
-				  ZL_OUTPUT_PHASE_STEP_CTRL_OP,
-				  ZL_POLL_PHASE_STEP_TIMEOUT_US);
-	if (rc)
-		return rc;
+	lockdep_assert_held(&zldev->phase_step_lock);
 
 	rc = zl3073x_write_u32(zldev, ZL_REG_OUTPUT_PHASE_STEP_DATA,
 			       step_cycles);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`guard`
- 外部函数：`zl3073x_chan_tie_write`
- 外部函数：`zl3073x_poll_zero_u8`
- 外部函数：`zl3073x_write_u16`
- 外部函数：`zl3073x_write_u32`
- 外部函数：`zl3073x_write_u8`
- 大写宏：`DPLL`
- 大写宏：`FIELD_PREP`
- 大写宏：`TIE`
- 大写宏：`ZL_DPLL_TIE_CTRL_OP`
- 大写宏：`ZL_DPLL_TIE_CTRL_OP_WR`
- 大写宏：`ZL_OUTPUT_PHASE_STEP_CTRL_DPLL`
- 大写宏：`ZL_OUTPUT_PHASE_STEP_CTRL_OP`
- 大写宏：`ZL_OUTPUT_PHASE_STEP_CTRL_OP_WRITE`
- 大写宏：`ZL_OUTPUT_PHASE_STEP_CTRL_TOD_STEP`
- 大写宏：`ZL_POLL_PHASE_STEP_TIMEOUT_US`
- 大写宏：`ZL_POLL_TIE_WR_TIMEOUT_US`
- 大写宏：`ZL_REG_DPLL_TIE_CTRL`
- 大写宏：`ZL_REG_OUTPUT_PHASE_STEP_CTRL`
- 大写宏：`ZL_REG_OUTPUT_PHASE_STEP_DATA`
- 大写宏：`ZL_REG_OUTPUT_PHASE_STEP_MASK`
- 大写宏：`ZL_REG_OUTPUT_PHASE_STEP_NUMBER`
- 外部类型：`All`
- 外部类型：`Convert`
- 外部类型：`Converts`
- 外部类型：`Return`
- 外部类型：`Wait`
- 外部类型：`zl3073x_dev`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-6891e0368b` → 本草稿移入 `cases/defect/auto-linux-6891e0368b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
