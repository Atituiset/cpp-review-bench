# auto-linux-819816d23b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#4f069ab1ec243e6b60dc438772905855c60774e8](https://github.com/torvalds/linux/commit/4f069ab1ec243e6b60dc438772905855c60774e8) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 148 |
| 编译错误数（gcc syntax-only） | 200（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4f069ab1ec243e6b60dc438772905855c60774e8 (https://github.com/torvalds/linux/commit/4f069ab1ec243e6b60dc438772905855c60774e8)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1240；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4f069ab1ec243e6b60dc438772905855c60774e8 Merge tag 'scsi-fixes' of git://git.kernel.org/pub/scm/linux/kernel/git/jejb/scsi :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1233,13 +1233,20 @@ static int alua_bus_attach(struct scsi_device *sdev)
 	INIT_LIST_HEAD(&h->node);
 
 	mutex_init(&h->init_mutex);
+	/*
+	 * alua_rtpg_queue() only queues an RTPG when sdev->handler_data
+	 * points at this alua_dh_data, so set it before alua_initialize()
+	 * otherwise the initial RTPG issued from alua_check_vpd() is
+	 * silently dropped and sdev->access_state is never populated.
+	 */
+	sdev->handler_data = h;
 	err = alua_initialize(sdev, h);
 	if (err != SCSI_DH_OK && err != SCSI_DH_DEV_OFFLINED)
 		goto failed;
 
-	sdev->handler_data = h;
 	return SCSI_DH_OK;
 failed:
+	sdev->handler_data = NULL;
 	kfree(h);
 	return err;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`callback_fn`
- 外部函数：`container_of`
- 外部函数：`flush_delayed_work`
- 外部函数：`get_unaligned_be16`
- 外部函数：`get_unaligned_be32`
- 外部函数：`host_byte`
- 外部函数：`kfree`
- 外部函数：`kfree_rcu`
- 外部函数：`kmalloc`
- 外部函数：`kref_get`
- 外部函数：`kref_get_unless_zero`
- 外部函数：`kref_init`
- 外部函数：`kref_put`
- 外部函数：`kzalloc`
- 外部函数：`kzalloc_obj`
- 外部函数：`list_add`
- 外部函数：`list_add_rcu`
- 外部函数：`list_add_tail`
- 外部函数：`list_del`
- 外部函数：`list_del_rcu`
- 外部函数：`list_splice_init`
- 外部函数：`lockdep_assert_held`
- 外部函数：`lockdep_is_held`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`mutex_init`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`pr_warn`
- 外部函数：`print_alua_state`
- 外部函数：`queue_delayed_work`
- 外部函数：`rcu_assign_pointer`
- 外部函数：`rcu_dereference`
- 外部函数：`rcu_dereference_protected`
- 外部函数：`rcu_read_lock`
- 外部函数：`rcu_read_unlock`
- 外部函数：`round_jiffies_up`
- 外部函数：`scsi_device_get`
- 外部函数：`scsi_device_put`
- 外部函数：`scsi_device_tpgs`
- 外部函数：`scsi_print_sense_hdr`
- 外部函数：`scsi_sense_valid`
- 外部函数：`scsi_test_unit_ready`
- 外部函数：`scsi_vpd_lun_id`
- 外部函数：`scsi_vpd_tpg_id`
- 外部函数：`sdev_printk`
- 外部函数：`spin_lock`
- 外部函数：`spin_lock_init`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_trylock_irqsave`
- 外部函数：`spin_unlock`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`strlen`
- 外部函数：`strncmp`
- 外部函数：`submit_stpg`
- 外部函数：`time_before`
- 大写宏：`ALUA`
- 大写宏：`ALUA_FAILOVER_RETRIES`
- 大写宏：`ALUA_FAILOVER_TIMEOUT`
- 大写宏：`ALUA_RTPG_EXT_HDR_UNSUPP`
- 大写宏：`ALUA_RTPG_SIZE`
- 大写宏：`ASC`
- 大写宏：`ATTENTION`
- 大写宏：`DID_NO_CONNECT`
- 大写宏：`ENOMEM`
- 大写宏：`ERR_PTR`
- 大写宏：`FIELD_GET`
- 大写宏：`GFP_KERNEL`
- 大写宏：`ILLEGAL_REQUEST`
- 大写宏：`INIT_DELAYED_WORK`
- 大写宏：`INIT_LIST_HEAD`
- 大写宏：`IS_ERR`
- 大写宏：`KERN_ERR`
- 大写宏：`KERN_INFO`
- 大写宏：`KERN_WARNING`
- 大写宏：`LIST_HEAD`
- 大写宏：`LU_NOT_ACCESSIBLE_ASYMMETRIC_ACCESS_STATE_TRANSITION`
- 大写宏：`NOT_READY`
- 大写宏：`NULL`
- 大写宏：`PTR_ERR`
- 大写宏：`RCU`
- 大写宏：`RTPG`
- 大写宏：`RTPG_FMT_EXT_HDR`
- 大写宏：`RTPG_FMT_MASK`
- 大写宏：`SCSI_ACCESS_STATE_ACTIVE`
- 大写宏：`SCSI_ACCESS_STATE_MASK`
- 大写宏：`SCSI_ACCESS_STATE_OFFLINE`
- 大写宏：`SCSI_ACCESS_STATE_OPTIMAL`
- 大写宏：`SCSI_ACCESS_STATE_PREFERRED`
- 大写宏：`SCSI_ACCESS_STATE_STANDBY`
- 大写宏：`SCSI_ACCESS_STATE_TRANSITIONING`
- 大写宏：`SCSI_ACCESS_STATE_UNAVAILABLE`
- 大写宏：`SCSI_DH_DEV_OFFLINED`
- 大写宏：`SCSI_DH_DEV_TEMP_BUSY`
- 大写宏：`SCSI_DH_DEV_UNSUPP`
- 大写宏：`SCSI_DH_IMM_RETRY`
- 大写宏：`SCSI_DH_IO`
- 大写宏：`SCSI_DH_NOMEM`
- 大写宏：`SCSI_DH_NOSYS`
- 大写宏：`SCSI_DH_OK`
- 大写宏：`SCSI_DH_RES_TEMP_UNAVAIL`
- 大写宏：`SCSI_DH_RETRY`
- 大写宏：`STPG`
- 大写宏：`SUCCESS`
- 大写宏：`T10`
- 大写宏：`TPGS`
- 大写宏：`TPGS_SUPPORT_LBA_DEPENDENT`
- 大写宏：`TPGS_SUPPORT_NONOPTIMIZED`
- 大写宏：`TPGS_SUPPORT_OFFLINE`
- 大写宏：`TPGS_SUPPORT_OPTIMIZED`
- 大写宏：`TPGS_SUPPORT_STANDBY`
- 大写宏：`TPGS_SUPPORT_TRANSITION`
- 大写宏：`TPGS_SUPPORT_UNAVAILABLE`
- 大写宏：`TUR`
- 大写宏：`TYPE_DISK`
- 大写宏：`UNIT`
- 大写宏：`UNIT_ATTENTION`
- 大写宏：`VPD`
- 大写宏：`WARN_ON`
- 大写宏：`WARN_ON_ONCE`
- 外部类型：`But`
- 外部类型：`Check`
- 外部类型：`Disable`
- 外部类型：`Do`
- 外部类型：`Generate`
- 外部类型：`If`
- 外部类型：`Internal`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Only`
- 外部类型：`Path`
- 外部类型：`Re`
- 外部类型：`Resubmit`
- 外部类型：`Retry`
- 外部类型：`Send`
- 外部类型：`So`
- 外部类型：`State`
- 外部类型：`Temporary`
- 外部类型：`The`
- 外部类型：`Transitioning`
- 外部类型：`Update`
- 外部类型：`Useable`
- 外部类型：`We`
- 外部类型：`delayed_work`
- 外部类型：`kref`
- 外部类型：`list_head`
- 外部类型：`mutex`
- 外部类型：`rcu_head`
- 外部类型：`scsi_device`
- 外部类型：`scsi_sense_hdr`
- 外部类型：`size_t`
- 外部类型：`spinlock_t`
- 外部类型：`work_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-819816d23b` → 本草稿移入 `cases/defect/auto-linux-819816d23b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
