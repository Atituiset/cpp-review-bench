# auto-linux-6f2cfc355c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#c45b73cd9ffad7f15712c9bc735a967c8f14e7b8](https://github.com/torvalds/linux/commit/c45b73cd9ffad7f15712c9bc735a967c8f14e7b8) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 15（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c45b73cd9ffad7f15712c9bc735a967c8f14e7b8 (https://github.com/torvalds/linux/commit/c45b73cd9ffad7f15712c9bc735a967c8f14e7b8)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1255；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c45b73cd9ffad7f15712c9bc735a967c8f14e7b8 Merge tag 'fbdev-for-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/deller/linux-fbdev :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -639,9 +639,17 @@ static int dlfb_handle_damage(struct dlfb_data *dlfb, int x, int y, int width, i
 	width = DL_ALIGN_UP(width + (x-aligned_x), sizeof(unsigned long));
 	x = aligned_x;
 
+	/*
+	 * info->var can describe the new mode before dlfb_ops_set_par()
+	 * installs the matching framebuffer; never render past the
+	 * framebuffer that is installed right now.
+	 */
 	if ((width <= 0) ||
 	    (x + width > dlfb->info->var.xres) ||
-	    (y + height > dlfb->info->var.yres)) {
+	    (y + height > dlfb->info->var.yres) ||
+	    (height > 0 &&
+	     ((u64)y + height - 1) * dlfb->info->fix.line_length +
+	     (u64)(x + width) * BPP > dlfb->info->fix.smem_len)) {
 		ret = -EINVAL;
 		goto unlock_ret;
 	}
@@ -1085,7 +1093,9 @@ static int dlfb_ops_set_par(struct fb_info *info)
 		return result;
 
 	dlfb->current_mode = fvs;
+	mutex_lock(&dlfb->render_mutex);
 	info->fix.line_length = line_length;
+	mutex_unlock(&dlfb->render_mutex);
 
 	if (dlfb->fb_count == 0) {
 
@@ -1209,6 +1219,7 @@ static int dlfb_realloc_framebuffer(struct dlfb_data *dlfb, struct fb_info *info
 	const void *old_fb = info->screen_buffer;
 	unsigned char *new_fb;
 	unsigned char *new_back = NULL;
+	char *old_back;
 
 	new_len = PAGE_ALIGN(new_len);
 
@@ -1235,11 +1246,6 @@ static int dlfb_realloc_framebuffer(struct dlfb_data *dlfb, struct fb_info *info
 			dlfb_deferred_vfree(dlfb, info->screen_buffer);
 		}
 
-		info->screen_buffer = new_fb;
-		info->fix.smem_len = new_len;
-		info->fix.smem_start = (unsigned long) new_fb;
-		info->flags = udlfb_info_flags;
-
 		/*
 		 * Second framebuffer copy to mirror the framebuffer state
 		 * on the physical USB device. We can function without this.
@@ -1251,10 +1257,28 @@ static int dlfb_realloc_framebuffer(struct dlfb_data *dlfb, struct fb_info *info
 		if (!new_back)
 			dev_info(info->dev,
 				 "No shadow/backing buffer allocated\n");
-		else {
-			dlfb_deferred_vfree(dlfb, dlfb->backing_buffer);
-			dlfb->backing_buffer = new_back;
-		}
+
+		/*
+		 * dlfb_render_hline() reads these buffers under
+		 * dlfb->render_mutex. Publish them under the same lock, so that
+		 * rendering never pairs the new framebuffer with the old shadow
+		 * buffer, and replace the shadow buffer even when no new one
+		 * could be allocated.
+		 */
+		mutex_lock(&dlfb->render_mutex);
+		old_back = dlfb->backing_buffer;
+		dlfb->backing_buffer = new_back;
+		info->screen_buffer = new_fb;
+		info->fix.smem_len = new_len;
+		info->fix.smem_start = (unsigned long) new_fb;
+		info->flags = udlfb_info_flags;
+		mutex_unlock(&dlfb->render_mutex);
+
+		/*
+		 * Only damage rendering used the old shadow buffer, and it
+		 * holds dlfb->render_mutex, so it can be freed directly.
+		 */
+		vfree(old_back);
 	}
 	return 0;
 }
@@ -1496,7 +1520,9 @@ static ssize_t edid_store(
 	if (!dlfb->edid || memcmp(src, dlfb->edid, src_size))
 		return -EINVAL;
 
+	mutex_lock(&fb_info->lock);
 	ret = dlfb_ops_set_par(fb_info);
+	mutex_unlock(&fb_info->lock);
 	if (ret)
 		return ret;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dev_info`
- 外部函数：`dlfb_deferred_vfree`
- 外部函数：`dlfb_ops_set_par`
- 外部函数：`memcmp`
- 大写宏：`DL_ALIGN_UP`
- 大写宏：`EINVAL`
- 大写宏：`NULL`
- 大写宏：`PAGE_ALIGN`
- 大写宏：`USB`
- 外部类型：`No`
- 外部类型：`Second`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-6f2cfc355c` → 本草稿移入 `cases/defect/auto-linux-6f2cfc355c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
