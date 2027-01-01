# auto-linux-da0e0973fb

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#37f23d0c103e4c7baf8f1667e5e66150bbad4e5f](https://github.com/torvalds/linux/commit/37f23d0c103e4c7baf8f1667e5e66150bbad4e5f) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 7 |
| 编译错误数（gcc syntax-only） | 18（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #37f23d0c103e4c7baf8f1667e5e66150bbad4e5f (https://github.com/torvalds/linux/commit/37f23d0c103e4c7baf8f1667e5e66150bbad4e5f)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 1566；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 37f23d0c103e4c7baf8f1667e5e66150bbad4e5f Merge tag 'drm-misc-fixes-2026-12-23' of https://gitlab.freedesktop.org/drm/misc/kernel into drm-fixes :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1563,7 +1563,7 @@ static void drm_vblank_restore(struct drm_device *dev, unsigned int pipe)
 	ktime_t t_vblank;
 	struct drm_vblank_crtc *vblank;
 	int framedur_ns;
-	u64 diff_ns;
+	s64 diff_ns;
 	u32 cur_vblank, diff = 1;
 	u32 max_vblank_count = drm_max_vblank_count(dev, pipe);
 
@@ -1583,8 +1583,23 @@ static void drm_vblank_restore(struct drm_device *dev, unsigned int pipe)
 					 &t_vblank, false);
 
 	diff_ns = ktime_to_ns(ktime_sub(t_vblank, vblank->time));
-	if (framedur_ns)
-		diff = DIV_ROUND_CLOSEST_ULL(diff_ns, framedur_ns);
+	if (framedur_ns) {
+		s64 frames = DIV_S64_ROUND_CLOSEST(diff_ns, framedur_ns);
+
+		/*
+		 * The timestamp computed from the scanline position can be up
+		 * to about a frame too early, e.g. when PSR has stopped the
+		 * timing generator and the scanline counter has jumped
+		 * backwards. A diff of -1 thus means no vblanks were missed.
+		 * Anything more negative is unexpected.
+		 */
+		if (frames == -1)
+			frames = 0;
+		else if (drm_WARN_ON_ONCE(dev, frames < 0))
+			frames = 0;
+
+		diff = frames;
+	}
 
 
 	drm_dbg_vbl(dev,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`drm_dbg_vbl`
- 外部函数：`ktime_sub`
- 外部函数：`ktime_to_ns`
- 大写宏：`DIV_ROUND_CLOSEST_ULL`
- 外部类型：`drm_device`
- 外部类型：`drm_vblank_crtc`
- 外部类型：`ktime_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-da0e0973fb` → 本草稿移入 `cases/defect/auto-linux-da0e0973fb/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
