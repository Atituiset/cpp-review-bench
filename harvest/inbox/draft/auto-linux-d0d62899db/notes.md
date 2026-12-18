# auto-linux-d0d62899db

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#d0d767939b4e8d581e6f4947b8b223282b99b8b1](https://github.com/torvalds/linux/commit/d0d767939b4e8d581e6f4947b8b223282b99b8b1) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d0d767939b4e8d581e6f4947b8b223282b99b8b1 (https://github.com/torvalds/linux/commit/d0d767939b4e8d581e6f4947b8b223282b99b8b1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 771；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d0d767939b4e8d581e6f4947b8b223282b99b8b1 Merge tag 'vfs-7.4-rc8.fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -649,6 +649,7 @@ static void cachefiles_collect_write(struct netfs_io_request *wreq,
 	uoff_t new_size;
 	uoff_t data_to = object->object_size;
 	uoff_t end = start + len;
+	uoff_t pad_end;
 	int ret;
 
 	if (!file)
@@ -767,14 +768,21 @@ static void cachefiles_collect_write(struct netfs_io_request *wreq,
 clear_gap:
 	/* We need to clear any partial padding that got jumped over.  It
 	 * *should* be all zeros, but shared-writable mmap exists...
+	 *
+	 * The padding is only the rest of the block that holds the EOF.
+	 * The backing file may be larger than that if another write to the
+	 * cache (such as a concurrent copy-to-cache from a second readahead
+	 * request) has written data beyond object_size and not been collected
+	 * yet: that data must not be cleared.
 	 */
-	if (old_size > data_to) {
-		trace_cachefiles_trunc(object, inode, data_to, old_size,
+	pad_end = umin(old_size, round_up(data_to, cache->bsize));
+	if (pad_end > data_to) {
+		trace_cachefiles_trunc(object, inode, data_to, pad_end,
 				       cachefiles_trunc_clear_padding);
 		ret = cachefiles_inject_write_error();
 		if (ret == 0)
 			ret = vfs_fallocate(file, FALLOC_FL_ZERO_RANGE,
-					    data_to, old_size - data_to);
+					    data_to, pad_end - data_to);
 		if (ret < 0) {
 			trace_cachefiles_io_error(object, inode, ret,
 						  cachefiles_trace_fallocate_error);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cachefiles_inject_write_error`
- 外部函数：`trace_cachefiles_io_error`
- 外部函数：`trace_cachefiles_trunc`
- 外部函数：`vfs_fallocate`
- 大写宏：`FALLOC_FL_ZERO_RANGE`
- 外部类型：`It`
- 外部类型：`We`
- 外部类型：`uoff_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-d0d62899db` → 本草稿移入 `cases/defect/auto-linux-d0d62899db/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
