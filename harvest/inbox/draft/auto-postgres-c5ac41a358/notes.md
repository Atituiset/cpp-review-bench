# auto-postgres-c5ac41a358

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#990982c8244a68a45c4642c74ac9619e9fb9b017](https://github.com/postgres/postgres/commit/990982c8244a68a45c4642c74ac9619e9fb9b017) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 18 |
| 编译错误数（gcc syntax-only） | 16（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #990982c8244a68a45c4642c74ac9619e9fb9b017 (https://github.com/postgres/postgres/commit/990982c8244a68a45c4642c74ac9619e9fb9b017)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1010；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 990982c8244a68a45c4642c74ac9619e9fb9b017 Track chunks on slab.c's emptyblocks list as free chunks :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -973,19 +973,14 @@ SlabStats(MemoryContext context,
 {
 	SlabContext *slab = (SlabContext *) context;
 	Size		nblocks = 0;
+	Size		nemptyblocks;
 	Size		freechunks = 0;
 	Size		totalspace;
-	Size		freespace = 0;
+	Size		freespace;
 	int			i;
 
 	Assert(SlabIsValid(slab));
 
-	/* Include context header in totalspace */
-	totalspace = Slab_CONTEXT_HDRSZ(slab->chunksPerBlock);
-
-	/* Add the space consumed by blocks in the emptyblocks list */
-	totalspace += (Size) dclist_count(&slab->emptyblocks) * slab->blockSize;
-
 	for (i = 0; i < SLAB_BLOCKLIST_COUNT; i++)
 	{
 		dlist_iter	iter;
@@ -995,20 +990,27 @@ SlabStats(MemoryContext context,
 			SlabBlock  *block = dlist_container(SlabBlock, node, iter.cur);
 
 			nblocks++;
-			totalspace += slab->blockSize;
-			freespace += slab->fullChunkSize * block->nfree;
 			freechunks += block->nfree;
 		}
 	}
 
+	nemptyblocks = dclist_count(&slab->emptyblocks);
+
+	/* We include all chunks on emptyblocks as freechunks too */
+	freechunks += nemptyblocks * slab->chunksPerBlock;
+	freespace = freechunks * slab->fullChunkSize;
+
+	/* Include context header and all blocks, including empty ones */
+	totalspace = Slab_CONTEXT_HDRSZ(slab->chunksPerBlock) +
+		(nblocks + nemptyblocks) * slab->blockSize;
+
 	if (printfunc)
 	{
 		char		stats_string[200];
 
-		/* XXX should we include free chunks on empty blocks? */
 		snprintf(stats_string, sizeof(stats_string),
-				 "%zu total in %zu blocks; %u empty blocks; %zu free (%zu chunks); %zu used",
-				 totalspace, nblocks, dclist_count(&slab->emptyblocks),
+				 "%zu total in %zu blocks; %zu empty blocks; %zu free (%zu chunks); %zu used",
+				 totalspace, nblocks, nemptyblocks,
 				 freespace, freechunks, totalspace - freespace);
 		printfunc(context, passthru, stats_string, print_to_stderr);
 	}
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dclist_count`
- 外部函数：`dlist_container`
- 外部函数：`free`
- 外部函数：`printfunc`
- 外部函数：`requested`
- 外部函数：`snprintf`
- 大写宏：`MEMORY_CONTEXT_CHECKING`
- 大写宏：`XXX`
- 外部类型：`Add`
- 外部类型：`Allocation`
- 外部类型：`Blocks`
- 外部类型：`Completely`
- 外部类型：`Include`
- 外部类型：`MemoryChunk`
- 外部类型：`MemoryContextData`
- 外部类型：`Size`
- 外部类型：`SlabBlock`
- 外部类型：`SlabCheck`
- 外部类型：`SlabContext`
- 外部类型：`Standard`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-c5ac41a358` → 本草稿移入 `cases/defect/auto-postgres-c5ac41a358/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
