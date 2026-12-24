# auto-linux-2c37857e18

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
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c45b73cd9ffad7f15712c9bc735a967c8f14e7b8 (https://github.com/torvalds/linux/commit/c45b73cd9ffad7f15712c9bc735a967c8f14e7b8)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 1452；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c45b73cd9ffad7f15712c9bc735a967c8f14e7b8 Merge tag 'fbdev-for-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/deller/linux-fbdev :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1028,10 +1028,19 @@ static int nvidiafb_release(struct fb_info *info, int user)
 	return err;
 }
 
+static void nvidiafb_destroy(struct fb_info *info)
+{
+	fb_dealloc_cmap(&info->cmap);
+	fb_destroy_modedb(info->monspecs.modedb);
+	kfree(info->pixmap.addr);
+	framebuffer_release(info);
+}
+
 static struct fb_ops nvidia_fb_ops = {
 	.owner          = THIS_MODULE,
 	.fb_open        = nvidiafb_open,
 	.fb_release     = nvidiafb_release,
+	.fb_destroy     = nvidiafb_destroy,
 	__FB_DEFAULT_IOMEM_OPS_RDWR,
 	.fb_check_var   = nvidiafb_check_var,
 	.fb_set_par     = nvidiafb_set_par,
@@ -1423,6 +1432,7 @@ static int nvidiafb_probe(struct pci_dev *pd, const struct pci_device_id *ent)
 	return 0;
 
 err_out_iounmap_fb:
+	fb_dealloc_cmap(&info->cmap);
 	arch_phys_wc_del(par->wc_cookie);
 	fb_destroy_modelist(&info->modelist);
 err_out_free_base1:
@@ -1444,13 +1454,9 @@ static void nvidiafb_remove(struct pci_dev *pd)
 	NVTRACE_ENTER();
 
 	nvidia_bl_exit(par);
-	unregister_framebuffer(info);
-
 	arch_phys_wc_del(par->wc_cookie);
-	fb_destroy_modedb(info->monspecs.modedb);
 	nvidia_delete_i2c_busses(par);
-	kfree(info->pixmap.addr);
-	framebuffer_release(info);
+	unregister_framebuffer(info);
 	NVTRACE_LEAVE();
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`arch_phys_wc_del`
- 外部函数：`fb_destroy_modedb`
- 外部函数：`fb_destroy_modelist`
- 外部函数：`framebuffer_release`
- 外部函数：`kfree`
- 外部函数：`nvidia_bl_exit`
- 外部函数：`nvidia_delete_i2c_busses`
- 外部函数：`unregister_framebuffer`
- 大写宏：`NVTRACE_ENTER`
- 大写宏：`NVTRACE_LEAVE`
- 大写宏：`THIS_MODULE`
- 外部类型：`fb_ops`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2c37857e18` → 本草稿移入 `cases/defect/auto-linux-2c37857e18/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
