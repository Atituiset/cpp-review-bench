# auto-linux-3c86b922f6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#03b7d7c0643bfc79f56f3b94ba170b808d483b79](https://github.com/torvalds/linux/commit/03b7d7c0643bfc79f56f3b94ba170b808d483b79) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 13 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #03b7d7c0643bfc79f56f3b94ba170b808d483b79 (https://github.com/torvalds/linux/commit/03b7d7c0643bfc79f56f3b94ba170b808d483b79)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 1（原始 PR diff 行 321；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 03b7d7c0643bfc79f56f3b94ba170b808d483b79 Merge tag 'block-7.4-20261210' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -318,23 +318,22 @@ static int zloop_update_seq_zone(struct zloop_device *zlo, unsigned int zone_no)
 
 	ret = vfs_getattr(&zone->file->f_path, &stat, STATX_SIZE, 0);
 	if (ret < 0) {
-		pr_err("%pg: Failed to get zone %u file stat (err=%d)\n",
-		       zlo->disk->part0, zone_no, ret);
+		pr_err("zloop%u: Failed to get zone %u file stat (err=%d)\n",
+		       zlo->id, zone_no, ret);
 		set_bit(ZLOOP_ZONE_SEQ_ERROR, &zone->flags);
 		return ret;
 	}
 
 	file_sectors = stat.size >> SECTOR_SHIFT;
 	if (file_sectors > zlo->zone_capacity) {
-		pr_err("%pg: Zone %u file too large (%llu sectors > %llu)\n",
-		       zlo->disk->part0, zone_no, file_sectors,
-		       zlo->zone_capacity);
+		pr_err("zloop%u: Zone %u file too large (%llu sectors > %llu)\n",
+		       zlo->id, zone_no, file_sectors, zlo->zone_capacity);
 		return -EINVAL;
 	}
 
 	if (!IS_ALIGNED(stat.size, zlo->block_size)) {
-		pr_err("%pg: Zone %u file size (%llu) not aligned to block size %u\n",
-		       zlo->disk->part0, zone_no, stat.size, zlo->block_size);
+		pr_err("zloop%u: Zone %u file size (%llu) not aligned to block size %u\n",
+		       zlo->id, zone_no, stat.size, zlo->block_size);
 		return -EINVAL;
 	}
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`large`
- 外部函数：`pr_err`
- 外部函数：`set_bit`
- 外部函数：`size`
- 外部函数：`stat`
- 外部函数：`vfs_getattr`
- 大写宏：`EINVAL`
- 大写宏：`IS_ALIGNED`
- 大写宏：`SECTOR_SHIFT`
- 大写宏：`STATX_SIZE`
- 大写宏：`ZLOOP_ZONE_SEQ_ERROR`
- 外部类型：`Failed`
- 外部类型：`Zone`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-3c86b922f6` → 本草稿移入 `cases/defect/auto-linux-3c86b922f6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
