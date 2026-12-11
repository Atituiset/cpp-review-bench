# auto-linux-5dbcf2fa95

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#591bf4d52209be4dec32fcbc573f2467e21adde5](https://github.com/torvalds/linux/commit/591bf4d52209be4dec32fcbc573f2467e21adde5) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #591bf4d52209be4dec32fcbc573f2467e21adde5 (https://github.com/torvalds/linux/commit/591bf4d52209be4dec32fcbc573f2467e21adde5)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1502；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 591bf4d52209be4dec32fcbc573f2467e21adde5 Merge tag 'media/v7.4-1' of git://git.kernel.org/pub/scm/linux/kernel/git/mchehab/linux-media :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1476,6 +1476,8 @@ static int __prepare_dmabuf(struct vb2_buffer *vb)
 		}
 
 		for (plane = 0; plane < vb->num_planes; ++plane) {
+			unsigned int max_length = planes[plane].length;
+
 			/*
 			 * This is an optimization to reduce dma_buf attachment/mapping.
 			 * When the same dma_buf is used for multiple planes, there is no need
@@ -1487,27 +1489,42 @@ static int __prepare_dmabuf(struct vb2_buffer *vb)
 					vb->planes[plane].dbuf_duplicated = true;
 					vb->planes[plane].dbuf = vb->planes[i].dbuf;
 					vb->planes[plane].mem_priv = vb->planes[i].mem_priv;
+					/* Reference transferred to vb->planes[plane] */
+					planes[plane].dbuf = NULL;
 					break;
 				}
 			}
 
 			if (vb->planes[plane].dbuf_duplicated)
 				continue;
 
+			/*
+			 * Find the maximum length among all planes sharing
+			 * this dma_buf and alloc_dev so that attach_dmabuf()
+			 * and map_dmabuf() validate the full required size.
+			 */
+			for (i = plane + 1; i < vb->num_planes; ++i) {
+				if (planes[i].dbuf == planes[plane].dbuf &&
+				    q->alloc_devs[i] == q->alloc_devs[plane])
+					max_length = max(max_length, planes[i].length);
+			}
+
 			/* Acquire each plane's memory */
 			mem_priv = call_ptr_memop(attach_dmabuf,
 						  vb,
 						  q->alloc_devs[plane] ? : q->dev,
 						  planes[plane].dbuf,
-						  planes[plane].length);
+						  max_length);
 			if (IS_ERR(mem_priv)) {
 				dprintk(q, 1, "failed to attach dmabuf\n");
 				ret = PTR_ERR(mem_priv);
-				goto err_put_vb2_buf;
+				goto err_put_planes;
 			}
 
 			vb->planes[plane].dbuf = planes[plane].dbuf;
 			vb->planes[plane].mem_priv = mem_priv;
+			/* Reference transferred to vb->planes[plane] */
+			planes[plane].dbuf = NULL;
 
 			/*
 			 * This pins the buffer(s) with dma_buf_map_attachment()). It's done
@@ -1518,7 +1535,7 @@ static int __prepare_dmabuf(struct vb2_buffer *vb)
 			if (ret) {
 				dprintk(q, 1, "failed to map dmabuf for plane %d\n",
 					plane);
-				goto err_put_vb2_buf;
+				goto err_put_planes;
 			}
 			vb->planes[plane].dbuf_mapped = 1;
 		}
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`call_memop`
- 外部函数：`call_ptr_memop`
- 外部函数：`dma_buf_map_attachment`
- 外部函数：`dprintk`
- 外部函数：`log_memop`
- 外部函数：`op`
- 外部函数：`pr_info`
- 大写宏：`IS_ERR`
- 大写宏：`IS_ERR_OR_NULL`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 外部类型：`Acquire`
- 外部类型：`It`
- 外部类型：`This`
- 外部类型：`When`
- 外部类型：`vb2_queue`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5dbcf2fa95` → 本草稿移入 `cases/defect/auto-linux-5dbcf2fa95/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
