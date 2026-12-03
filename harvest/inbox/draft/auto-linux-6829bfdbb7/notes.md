# auto-linux-6829bfdbb7

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#700737df3b825a1b9d0724acfc62b177f1e723df](https://github.com/torvalds/linux/commit/700737df3b825a1b9d0724acfc62b177f1e723df) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 55 |
| 编译错误数（gcc syntax-only） | 47（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #700737df3b825a1b9d0724acfc62b177f1e723df (https://github.com/torvalds/linux/commit/700737df3b825a1b9d0724acfc62b177f1e723df)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 700737df3b825a1b9d0724acfc62b177f1e723df vhost: reject used ring batches larger than the ring :: PR 修复动作推断：修复前越界访问（加边界/长度检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3181,6 +3181,7 @@ static int vhost_add_used_n_in_order(struct vhost_virtqueue *vq,
 {
 	vring_used_elem_t __user *used;
 	u16 old, new = vq->last_used_idx;
+	unsigned int total = 0;
 	int start, i;
 
 	if (!nheads)
@@ -3189,6 +3190,12 @@ static int vhost_add_used_n_in_order(struct vhost_virtqueue *vq,
 	start = vq->last_used_idx & (vq->num - 1);
 
 	for (i = 0; i < count; i++) {
+		total += nheads[i];
+		if (unlikely(total > vq->num)) {
+			vq_err(vq, "Added %u > %u used heads\n",
+			       total, vq->num);
+			return -EINVAL;
+		}
 		if (vhost_put_used(vq, &heads[i], start, 1)) {
 			vq_err(vq, "Failed to write used");
 			return -EFAULT;
@@ -3245,6 +3252,11 @@ int vhost_add_used_n(struct vhost_virtqueue *vq, struct vring_used_elem *heads,
 	bool in_order = vhost_has_feature(vq, VIRTIO_F_IN_ORDER);
 	int r;
 
+	if (unlikely(count > vq->num)) {
+		vq_err(vq, "Added %u > %u used entries\n", count, vq->num);
+		return -EINVAL;
+	}
+
 	if (!in_order || !nheads)
 		r = vhost_add_used_n_ooo(vq, heads, count);
 	else
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__copy_to_user`
- 外部函数：`copy_to_iter`
- 外部函数：`iov_iter_init`
- 外部函数：`kfree`
- 外部函数：`list_add_tail`
- 外部函数：`max`
- 外部函数：`min`
- 外部函数：`set_bit_user`
- 外部函数：`spin_lock`
- 外部函数：`spin_unlock`
- 外部函数：`unlikely`
- 外部函数：`vhost_backend_has_feature`
- 外部函数：`vhost_iotlb_itree_first`
- 外部函数：`vhost_new_msg`
- 外部函数：`vq_err`
- 外部函数：`wake_up_interruptible_poll`
- 大写宏：`ARRAY_SIZE`
- 大写宏：`EAGAIN`
- 大写宏：`EFAULT`
- 大写宏：`ENOBUFS`
- 大写宏：`ENOMEM`
- 大写宏：`EPERM`
- 大写宏：`EPOLLIN`
- 大写宏：`EPOLLRDNORM`
- 大写宏：`HVA`
- 大写宏：`ITER_DEST`
- 大写宏：`NULL`
- 大写宏：`VHOST_ACCESS_WO`
- 大写宏：`VHOST_ADDR_USED`
- 大写宏：`VHOST_BACKEND_F_IOTLB_MSG_V2`
- 大写宏：`VHOST_IOTLB_MISS`
- 大写宏：`VHOST_IOTLB_MSG`
- 大写宏：`VHOST_IOTLB_MSG_V2`
- 大写宏：`VHOST_PAGE_SIZE`
- 外部类型：`Failed`
- 外部类型：`GPAs`
- 外部类型：`Mak`
- 外部类型：`More`
- 外部类型：`So`
- 外部类型：`This`
- 外部类型：`iov_iter`
- 外部类型：`iovec`
- 外部类型：`uintptr_t`
- 外部类型：`vhost_dev`
- 外部类型：`vhost_iotlb`
- 外部类型：`vhost_iotlb_map`
- 外部类型：`vhost_iotlb_msg`
- 外部类型：`vhost_msg_node`
- 外部类型：`vhost_virtqueue`
- 外部类型：`vring_used_elem`
- 外部类型：`vring_used_elem_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-6829bfdbb7` → 本草稿移入 `cases/defect/auto-linux-6829bfdbb7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
