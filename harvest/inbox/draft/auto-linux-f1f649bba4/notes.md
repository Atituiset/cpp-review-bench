# auto-linux-f1f649bba4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#36a892d0dc65d9e8720dba821643dd267079a54e](https://github.com/torvalds/linux/commit/36a892d0dc65d9e8720dba821643dd267079a54e) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 142 |
| 编译错误数（gcc syntax-only） | 372（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #36a892d0dc65d9e8720dba821643dd267079a54e (https://github.com/torvalds/linux/commit/36a892d0dc65d9e8720dba821643dd267079a54e)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 646；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 36a892d0dc65d9e8720dba821643dd267079a54e Merge tag 'media/v7.5-1' of git://git.kernel.org/pub/scm/linux/kernel/git/mchehab/linux-media :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -643,8 +643,12 @@ static void extron_irq_work_handler(struct work_struct *work)
 			extron_read_edid(port);
 		}
 	}
-	if (update_pa)
-		cec_s_phys_addr(port->adap, pa, false);
+	if (update_pa || update_has_edid) {
+		if (has_edid)
+			cec_s_phys_addr(port->adap, pa, false);
+		else
+			cec_phys_addr_invalidate(port->adap);
+	}
 }
 
 static void extron_process_received(struct extron_port *port, const char *data)
@@ -1403,6 +1407,8 @@ static void extron_disconnect(struct serio *serio)
 	extron->serio = NULL;
 	serio_set_drvdata(serio, NULL);
 	serio_close(serio);
+	v4l2_device_unregister(&extron->v4l2_dev);
+	kfree(extron);
 }
 
 static int extron_setup(struct extron *extron)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cancel_delayed_work_sync`
- 外部函数：`cec_allocate_adapter`
- 外部函数：`cec_delete_adapter`
- 外部函数：`cec_get_edid_spa_location`
- 外部函数：`cec_received_msg`
- 外部函数：`cec_s_phys_addr`
- 外部函数：`cec_transmit_done`
- 外部函数：`container_of`
- 外部函数：`dev_err`
- 外部函数：`dev_info`
- 外部函数：`dev_name`
- 外部函数：`dev_warn`
- 外部函数：`div_u64`
- 外部函数：`hex2bin`
- 外部函数：`init_completion`
- 外部函数：`kfree`
- 外部函数：`ktime_get`
- 外部函数：`ktime_set`
- 外部函数：`kzalloc_obj`
- 外部函数：`memchr`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`mutex_init`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_lock_interruptible`
- 外部函数：`mutex_unlock`
- 外部函数：`s`
- 外部函数：`schedule_delayed_work`
- 外部函数：`schedule_work`
- 外部函数：`serio_close`
- 外部函数：`serio_set_drvdata`
- 外部函数：`serio_write`
- 外部函数：`snprintf`
- 外部函数：`spin_lock_init`
- 外部函数：`spin_lock_irqsave`
- 外部函数：`spin_unlock_irqrestore`
- 外部函数：`sscanf`
- 外部函数：`strcmp`
- 外部函数：`strlen`
- 外部函数：`strscpy`
- 外部函数：`usleep_range`
- 外部函数：`v4l2_ctrl_handler_init`
- 外部函数：`v4l2_ctrl_new_std`
- 外部函数：`v4l2_ctrl_s_ctrl`
- 外部函数：`version`
- 外部函数：`video_set_drvdata`
- 外部函数：`wait_for_completion_killable_timeout`
- 外部函数：`wait_for_completion_timeout`
- 大写宏：`ASCII`
- 大写宏：`CCEC`
- 大写宏：`CEC`
- 大写宏：`CEC_CAP_DEFAULTS`
- 大写宏：`CEC_CAP_LOG_ADDRS`
- 大写宏：`CEC_CAP_MONITOR_ALL`
- 大写宏：`CEC_PHYS_ADDR_INVALID`
- 大写宏：`CRC`
- 大写宏：`CTA`
- 大写宏：`EDID`
- 大写宏：`EINTR`
- 大写宏：`EIO`
- 大写宏：`ENODEV`
- 大写宏：`ENOENT`
- 大写宏：`ENOMEM`
- 大写宏：`EPROTO`
- 大写宏：`ETIMEDOUT`
- 大写宏：`HDCP`
- 大写宏：`HPD`
- 大写宏：`INIT_WORK`
- 大写宏：`NULL`
- 大写宏：`NUM_MSGS`
- 大写宏：`PTR_ERR_OR_ZERO`
- 大写宏：`UF256`
- 大写宏：`V4L2_CAP_EDID`
- 大写宏：`V4L2_CID_DV_RX_POWER_PRESENT`
- 大写宏：`V4L2_CID_DV_TX_EDID_PRESENT`
- 大写宏：`V4L2_CID_DV_TX_HOTPLUG`
- 大写宏：`VFL_DIR_RX`
- 大写宏：`VFL_DIR_TX`
- 大写宏：`VGA`
- 大写宏：`VIC`
- 大写宏：`WHDCP`
- 大写宏：`WI1`
- 大写宏：`WLS`
- 大写宏：`WO0`
- 大写宏：`WO20`
- 外部类型：`Always`
- 外部类型：`Attempt`
- 外部类型：`Avoid`
- 外部类型：`Bld`
- 外部类型：`Block`
- 外部类型：`Blocks`
- 外部类型：`Capability`
- 外部类型：`CcecI1`
- 外部类型：`CcecO0`
- 外部类型：`CcecO20`
- 外部类型：`Check`
- 外部类型：`DTDs`
- 外部类型：`Data`
- 外部类型：`Disable`
- 外部类型：`EDIDs`
- 外部类型：`EdidI01`
- 外部类型：`EdidR`
- 外部类型：`Enable`
- 外部类型：`Engine`
- 外部类型：`Established`
- 外部类型：`Extended`
- 外部类型：`Extron`
- 外部类型：`Find`
- 外部类型：`HPDs`
- 外部类型：`Hdcp`
- 外部类型：`Ihpd1`
- 外部类型：`Inf02`
- 外部类型：`Ipn`
- 外部类型：`LcecI1`
- 外部类型：`LcecO`
- 外部类型：`Monitor`
- 外部类型：`Name`
- 外部类型：`Obtain`
- 外部类型：`Pno`
- 外部类型：`Pull`
- 外部类型：`Query`
- 外部类型：`Return`
- 外部类型：`Search`
- 外部类型：`Set`
- 外部类型：`Sig`
- 外部类型：`Signal`
- 外部类型：`Specifically`
- 外部类型：`Store`
- 外部类型：`String`
- 外部类型：`Tag`
- 外部类型：`The`
- 外部类型：`Timings`
- 外部类型：`Type`
- 外部类型：`Unit`
- 外部类型：`Unsupported`
- 外部类型：`Up`
- 外部类型：`Update`
- 外部类型：`Upl`
- 外部类型：`Use`
- 外部类型：`Ver39`
- 外部类型：`Version`
- 外部类型：`Video`
- 外部类型：`W1ihpd`
- 外部类型：`cec_msg`
- 外部类型：`extron`
- 外部类型：`extron_port`
- 外部类型：`serio`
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

1. 完成上面检查清单后评论 `/case accept auto-linux-f1f649bba4` → 本草稿移入 `cases/defect/auto-linux-f1f649bba4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
