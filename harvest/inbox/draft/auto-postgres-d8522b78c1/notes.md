# auto-postgres-d8522b78c1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#248ecaffc879230b40498ad5016c8a312887a691](https://github.com/postgres/postgres/commit/248ecaffc879230b40498ad5016c8a312887a691) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 18（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #248ecaffc879230b40498ad5016c8a312887a691 (https://github.com/postgres/postgres/commit/248ecaffc879230b40498ad5016c8a312887a691)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 9（原始 PR diff 行 901；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 248ecaffc879230b40498ad5016c8a312887a691 Fix incremental backups after relation truncation and extension :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -709,6 +709,7 @@ GetFileBackupMethod(IncrementalBackupInfo *ib, const char *path,
 	BlockNumber limit_block;
 	BlockNumber start_blkno;
 	BlockNumber stop_blkno;
+	bool		add_last_block;
 	RelFileLocator rlocator;
 	BlockRefTableEntry *brtentry;
 	unsigned	i;
@@ -838,11 +839,26 @@ GetFileBackupMethod(IncrementalBackupInfo *ib, const char *path,
 								segno, size));
 
 	/*
-	 * This will write *absolute* block numbers into the output array, but
-	 * we'll transpose them below.
+	 * When a relation grows again after being truncated, COPY can allocate
+	 * more blocks than it needs. The unused blocks at the end of the segment
+	 * contain only zeros, and the WAL summary may have no entry for them.
+	 *
+	 * Include the last block in the incremental backup so pg_combinebackup
+	 * knows how long the segment should be. If the restored segment is too
+	 * short, PostgreSQL treats it as the end of the relation and does not
+	 * read any later segments.
+	 *
+	 * When we add the last block ourselves, leave it out of the WAL summary
+	 * lookup so we do not include it twice.
 	 */
-	nblocks = BlockRefTableEntryGetBlocks(brtentry, start_blkno, stop_blkno,
+	add_last_block = limit_block < stop_blkno;
+	nblocks = BlockRefTableEntryGetBlocks(brtentry, start_blkno,
+										  add_last_block ? stop_blkno - 1 : stop_blkno,
 										  relative_block_numbers, RELSEG_SIZE);
+
+	if (add_last_block)
+		relative_block_numbers[nblocks++] = stop_blkno - 1;
+
 	Assert(nblocks <= RELSEG_SIZE);
 
 	/*
@@ -898,18 +914,12 @@ GetFileBackupMethod(IncrementalBackupInfo *ib, const char *path,
 		 * treat blocks from older backups as valid current contents even if
 		 * they were subsequently truncated away.
 		 */
-		if (*truncation_block_length < relative_limit)
+		if (*truncation_block_length > relative_limit)
 			*truncation_block_length = relative_limit;
-
-		/*
-		 * We also can't set a truncation_block_length in excess of the
-		 * segment size, since the reconstructed file can't be larger than
-		 * that.
-		 */
-		if (*truncation_block_length > RELSEG_SIZE)
-			*truncation_block_length = RELSEG_SIZE;
 	}
 
+	Assert(*truncation_block_length <= RELSEG_SIZE);
+
 	/* Send it incrementally. */
 	return BACK_UP_FILE_INCREMENTALLY;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`BACK_UP_FILE_INCREMENTALLY`
- 大写宏：`RELSEG_SIZE`
- 外部类型：`BlockNumber`
- 外部类型：`BlockRefTableEntry`
- 外部类型：`RelFileLocator`
- 外部类型：`Send`
- 外部类型：`This`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-d8522b78c1` → 本草稿移入 `cases/defect/auto-postgres-d8522b78c1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
