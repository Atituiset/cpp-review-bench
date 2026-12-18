# auto-linux-2e934ff0c9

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
| 外部依赖数（dep_count） | 112 |
| 编译错误数（gcc syntax-only） | 97（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d0d767939b4e8d581e6f4947b8b223282b99b8b1 (https://github.com/torvalds/linux/commit/d0d767939b4e8d581e6f4947b8b223282b99b8b1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1130；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d0d767939b4e8d581e6f4947b8b223282b99b8b1 Merge tag 'vfs-7.4-rc8.fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/vfs/vfs :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1127,7 +1127,7 @@ struct file *bdev_file_open_by_path(const char *path, blk_mode_t mode,
 	file = bdev_file_open_by_dev(dev, mode, holder, hops);
 	if (!IS_ERR(file) && (mode & BLK_OPEN_WRITE)) {
 		if (bdev_read_only(file_bdev(file))) {
-			fput(file);
+			bdev_fput(file);
 			file = ERR_PTR(-EACCES);
 		}
 	}
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__var_waitqueue`
- 外部函数：`alloc_file_pseudo_noaccount`
- 外部函数：`atomic_dec_and_test`
- 外部函数：`atomic_inc`
- 外部函数：`atomic_read`
- 外部函数：`bdev_disk_changed`
- 外部函数：`bdev_is_partition`
- 外部函数：`bdev_logical_block_size`
- 外部函数：`bdev_nowait`
- 外部函数：`bdev_nr_sectors`
- 外部函数：`bdev_read_only`
- 外部函数：`bdev_set_flag`
- 外部函数：`bdev_test_flag`
- 外部函数：`bdev_whole`
- 外部函数：`bdev_write_inode`
- 外部函数：`blk_request_module`
- 外部函数：`blksize_bits`
- 外部函数：`container_of`
- 外部函数：`devcgroup_check_permission`
- 外部函数：`disk_block_events`
- 外部函数：`disk_unblock_events`
- 外部函数：`filemap_sample_wb_err`
- 外部函数：`finish_wait`
- 外部函数：`fput`
- 外部函数：`get_order`
- 外部函数：`i_size_read`
- 外部函数：`ihold`
- 外部函数：`ilookup`
- 外部函数：`inode_unhashed`
- 外部函数：`iput`
- 外部函数：`kill_bdev`
- 外部函数：`kobject_get_unless_zero`
- 外部函数：`lockdep_assert_held`
- 外部函数：`mapping_set_folio_min_order`
- 外部函数：`module_put`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`open`
- 外部函数：`pr_warn_ratelimited`
- 外部函数：`prepare_to_wait`
- 外部函数：`put_device`
- 外部函数：`release`
- 外部函数：`schedule`
- 外部函数：`sync_blockdev`
- 外部函数：`test_bit`
- 外部函数：`try_module_get`
- 外部函数：`wake_up_var`
- 大写宏：`BDEV_I`
- 大写宏：`BD_INODE`
- 大写宏：`BD_WRITE_HOLDER`
- 大写宏：`BLKRRPART`
- 大写宏：`BLK_OPEN_EXCL`
- 大写宏：`BLK_OPEN_NDELAY`
- 大写宏：`BLK_OPEN_READ`
- 大写宏：`BLK_OPEN_RESTRICT_WRITES`
- 大写宏：`BLK_OPEN_STRICT_SCAN`
- 大写宏：`BLK_OPEN_WRITE`
- 大写宏：`BLK_OPEN_WRITE_IOCTL`
- 大写宏：`BUG_ON`
- 大写宏：`CONFIG_BLOCK_LEGACY_AUTOLOAD`
- 大写宏：`DEFINE_WAIT`
- 大写宏：`DEVCG_ACC_READ`
- 大写宏：`DEVCG_ACC_WRITE`
- 大写宏：`DEVCG_DEV_BLOCK`
- 大写宏：`DISK_EVENT_FLAG_BLOCK_ON_EXCL_WRITE`
- 大写宏：`EACCES`
- 大写宏：`EBUSY`
- 大写宏：`EINVAL`
- 大写宏：`EIO`
- 大写宏：`ENOMEDIUM`
- 大写宏：`ENXIO`
- 大写宏：`ERR_PTR`
- 大写宏：`FMODE_CAN_ODIRECT`
- 大写宏：`FMODE_NOWAIT`
- 大写宏：`FMODE_WRITE_RESTRICTED`
- 大写宏：`GD_NEED_PART_SCAN`
- 大写宏：`IS_ENABLED`
- 大写宏：`IS_ERR`
- 大写宏：`I_BDEV`
- 大写宏：`MAJOR`
- 大写宏：`MINOR`
- 大写宏：`NULL`
- 大写宏：`O_LARGEFILE`
- 大写宏：`O_NDELAY`
- 大写宏：`O_RDONLY`
- 大写宏：`O_RDWR`
- 大写宏：`O_WRONLY`
- 大写宏：`PAGE_SIZE`
- 大写宏：`TASK_UNINTERRUPTIBLE`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`Also`
- 外部类型：`Any`
- 外部类型：`Block`
- 外部类型：`Blocking`
- 外部类型：`Claim`
- 外部类型：`If`
- 外部类型：`Let`
- 外部类型：`Note`
- 外部类型：`Only`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`We`
- 外部类型：`Writes`
- 外部类型：`bdev_inode`
- 外部类型：`blk_holder_ops`
- 外部类型：`blk_mode_t`
- 外部类型：`block_device`
- 外部类型：`dev_t`
- 外部类型：`file`
- 外部类型：`gendisk`
- 外部类型：`inode`
- 外部类型：`loff_t`
- 外部类型：`wait_queue_head_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-2e934ff0c9` → 本草稿移入 `cases/defect/auto-linux-2e934ff0c9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
