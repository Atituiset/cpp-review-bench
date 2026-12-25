# auto-linux-3bdaaac5ba

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#a79543c10b2022bbe6bc557a4c2f945f3b959e9e](https://github.com/torvalds/linux/commit/a79543c10b2022bbe6bc557a4c2f945f3b959e9e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a79543c10b2022bbe6bc557a4c2f945f3b959e9e (https://github.com/torvalds/linux/commit/a79543c10b2022bbe6bc557a4c2f945f3b959e9e)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 774；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a79543c10b2022bbe6bc557a4c2f945f3b959e9e Merge tag 'gfs2-for-7.5' of git://git.kernel.org/pub/scm/linux/kernel/git/gfs2/linux-gfs2 :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -768,12 +768,20 @@ static int get_leaf(struct gfs2_inode *dip, u64 leaf_no,
 	struct inode *inode = &dip->i_inode;
 	struct gfs2_glock *gl = gfs2_inode_glock(inode);
 	struct gfs2_sbd *sdp = GFS2_SB(inode);
+	struct gfs2_leaf *leaf;
 	int error;
 
 	error = gfs2_meta_read(gl, leaf_no, DIO_WAIT, 0, bhp);
-	if (!error && gfs2_metatype_check(sdp, *bhp, GFS2_METATYPE_LF)) {
+	if (error)
+		return error;
+	if (gfs2_metatype_check(sdp, *bhp, GFS2_METATYPE_LF)) {
 		/* pr_info("block num=%llu\n", leaf_no); */
-		error = -EIO;
+		return -EIO;
+	}
+	leaf = (struct gfs2_leaf *)(*bhp)->b_data;
+	if (be16_to_cpu(leaf->lf_depth) > dip->i_depth) {
+		gfs2_consist_inode(dip);
+		return -EIO;
 	}
 
 	return error;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`gfs2_inode_glock`
- 外部函数：`gfs2_meta_read`
- 外部函数：`gfs2_metatype_check`
- 外部函数：`pr_info`
- 大写宏：`DIO_WAIT`
- 大写宏：`EIO`
- 大写宏：`GFS2_METATYPE_LF`
- 大写宏：`GFS2_SB`
- 外部类型：`gfs2_glock`
- 外部类型：`gfs2_sbd`
- 外部类型：`inode`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-3bdaaac5ba` → 本草稿移入 `cases/defect/auto-linux-3bdaaac5ba/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
