# auto-linux-2a7f83dca1

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#0df89587a56e0f0392a9d5380334fb87ec4f2690](https://github.com/torvalds/linux/commit/0df89587a56e0f0392a9d5380334fb87ec4f2690) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 78 |
| 编译错误数（gcc syntax-only） | 219（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0df89587a56e0f0392a9d5380334fb87ec4f2690 (https://github.com/torvalds/linux/commit/0df89587a56e0f0392a9d5380334fb87ec4f2690)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 1354；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0df89587a56e0f0392a9d5380334fb87ec4f2690 Merge tag 'mmc-v7.4-rc1-2' of git://git.kernel.org/pub/scm/linux/kernel/git/ulfh/mmc :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1149,8 +1149,10 @@ static int msb_update_block(struct msb_data *msb, u16 lba,
 		if (error)
 			goto out;
 
-		dbg_verbose("block update: erasing the old block");
-		msb_erase_block(msb, pba);
+		if (pba != MS_BLOCK_INVALID) {
+			dbg_verbose("block update: erasing the old block");
+			msb_erase_block(msb, pba);
+		}
 		msb->lba_to_pba_table[lba] = new_pba;
 		return 0;
 	}
@@ -1350,12 +1352,8 @@ static int msb_ftl_initialize(struct msb_data *msb)
 		kmalloc_objs(u16, msb->logical_block_count);
 
 	if (!msb->used_blocks_bitmap || !msb->lba_to_pba_table ||
-						!msb->erased_blocks_bitmap) {
-		bitmap_free(msb->used_blocks_bitmap);
-		bitmap_free(msb->erased_blocks_bitmap);
-		kfree(msb->lba_to_pba_table);
+						!msb->erased_blocks_bitmap)
 		return -ENOMEM;
-	}
 
 	for (i = 0; i < msb->zone_count; i++)
 		msb->free_block_count[i] = MS_BLOCKS_IN_ZONE;
@@ -1952,6 +1950,7 @@ static void msb_data_clear(struct msb_data *msb)
 	bitmap_free(msb->erased_blocks_bitmap);
 	kfree(msb->lba_to_pba_table);
 	kfree(msb->cache);
+	kfree(msb->block_buffer);
 	msb->card = NULL;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__clear_bit`
- 外部函数：`__set_bit`
- 外部函数：`bitmap_free`
- 外部函数：`bitmap_weight`
- 外部函数：`complete`
- 外部函数：`cpu_to_be16`
- 外部函数：`dbg`
- 外部函数：`dbg_verbose`
- 外部函数：`int`
- 外部函数：`kfree`
- 外部函数：`kmalloc_objs`
- 外部函数：`memset`
- 外部函数：`memstick_get_drvdata`
- 外部函数：`memstick_init_req`
- 外部函数：`memstick_new_req`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`offsetof`
- 外部函数：`pr_err`
- 外部函数：`pr_notice`
- 外部函数：`set_param`
- 外部函数：`test_bit`
- 外部函数：`time_after`
- 外部函数：`wait_for_completion`
- 大写宏：`BUG`
- 大写宏：`EBADMSG`
- 大写宏：`EFAULT`
- 大写宏：`EINVAL`
- 大写宏：`EIO`
- 大写宏：`ENODEV`
- 大写宏：`ENOMEM`
- 大写宏：`ENXIO`
- 大写宏：`EROFS`
- 大写宏：`HACK`
- 大写宏：`MEMSTICK_CAP_AUTO_GET_INT`
- 大写宏：`MEMSTICK_CP_BLOCK`
- 大写宏：`MEMSTICK_CP_OVERWRITE`
- 大写宏：`MEMSTICK_INTERFACE`
- 大写宏：`MEMSTICK_INT_CED`
- 大写宏：`MEMSTICK_INT_CMDNAK`
- 大写宏：`MEMSTICK_INT_ERR`
- 大写宏：`MEMSTICK_OVERWRITE_BKST`
- 大写宏：`MEMSTICK_PAR4`
- 大写宏：`MEMSTICK_POWER`
- 大写宏：`MEMSTICK_POWER_OFF`
- 大写宏：`MEMSTICK_POWER_ON`
- 大写宏：`MEMSTICK_SERIAL`
- 大写宏：`MEMSTICK_SYS_BAMD`
- 大写宏：`MEMSTICK_SYS_PAM`
- 大写宏：`MSB_PS_CONFIRM`
- 大写宏：`MSB_PS_SEND_SWITCH_COMMAND`
- 大写宏：`MSB_PS_SWICH_HOST`
- 大写宏：`MSB_RS_CONFIRM`
- 大写宏：`MSB_RS_SEND`
- 大写宏：`MSB_SC_RECEIVE_INT_REQ`
- 大写宏：`MSB_SC_SEND_COMMAND`
- 大写宏：`MSB_SC_SEND_INT_REQ`
- 大写宏：`MSB_SC_SEND_WRITE_OOB`
- 大写宏：`MSB_SC_SEND_WRITE_PARAMS`
- 大写宏：`MS_BLOCKS_IN_ZONE`
- 大写宏：`MS_CMD_BLOCK_ERASE`
- 大写宏：`MS_CMD_BLOCK_WRITE`
- 大写宏：`MS_CMD_RESET`
- 大写宏：`MS_TPC_GET_INT`
- 大写宏：`MS_TPC_SET_CMD`
- 大写宏：`MS_TPC_SET_RW_REG_ADRS`
- 大写宏：`MS_TPC_WRITE_REG`
- 大写宏：`NULL`
- 大写宏：`WARN_ON`
- 外部类型：`Failed`
- 外部类型：`Invalidate`
- 外部类型：`No`
- 外部类型：`Reset`
- 外部类型：`Set`
- 外部类型：`Switch`
- 外部类型：`memstick_dev`
- 外部类型：`memstick_host`
- 外部类型：`memstick_request`
- 外部类型：`ms_extra_data_register`
- 外部类型：`ms_id_register`
- 外部类型：`ms_param_register`
- 外部类型：`ms_register`
- 外部类型：`msb_data`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2a7f83dca1` → 本草稿移入 `cases/defect/auto-linux-2a7f83dca1/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
