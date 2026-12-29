# auto-linux-9eccbf919e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#2f51b68ea3e150874379de6d0090944d35049613](https://github.com/torvalds/linux/commit/2f51b68ea3e150874379de6d0090944d35049613) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 137 |
| 编译错误数（gcc syntax-only） | 194（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2f51b68ea3e150874379de6d0090944d35049613 (https://github.com/torvalds/linux/commit/2f51b68ea3e150874379de6d0090944d35049613)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 926；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2f51b68ea3e150874379de6d0090944d35049613 Merge tag 'tty-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/gregkh/tty :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -894,7 +894,8 @@ static int get_serial_info(struct tty_struct *tty, struct serial_struct *ss)
 	struct serial_state *state = tty->driver_data;
 	unsigned int close_delay, closing_wait;
 
-	tty_lock(tty);
+	guard(mutex)(&state->tport.mutex);
+
 	close_delay = jiffies_to_msecs(state->tport.close_delay) / 10;
 	closing_wait = state->tport.closing_wait;
 	if (closing_wait != ASYNC_CLOSING_WAIT_NONE)
@@ -908,7 +909,7 @@ static int get_serial_info(struct tty_struct *tty, struct serial_struct *ss)
 	ss->close_delay = close_delay;
 	ss->closing_wait = closing_wait;
 	ss->custom_divisor = state->custom_divisor;
-	tty_unlock(tty);
+
 	return 0;
 }
 
@@ -917,17 +918,18 @@ static int set_serial_info(struct tty_struct *tty, struct serial_struct *ss)
 	struct serial_state *state = tty->driver_data;
 	struct tty_port *port = &state->tport;
 	bool change_spd;
-	int 			retval = 0;
 	unsigned int close_delay, closing_wait;
 
-	tty_lock(tty);
+	guard(mutex)(&port->mutex);
+
+	/* hung up meanwhile? */
+	if (!port->tty)
+		return -EIO;
+
 	change_spd = ((ss->flags ^ port->flags) & ASYNC_SPD_MASK) ||
 		ss->custom_divisor != state->custom_divisor;
-	if (ss->irq || ss->port != state->port ||
-			ss->xmit_fifo_size != XMIT_FIFO_SIZE) {
-		tty_unlock(tty);
+	if (ss->irq || ss->port != state->port || ss->xmit_fifo_size != XMIT_FIFO_SIZE)
 		return -EINVAL;
-	}
 
 	close_delay = msecs_to_jiffies(ss->close_delay * 10);
 	closing_wait = ss->closing_wait;
@@ -938,21 +940,17 @@ static int set_serial_info(struct tty_struct *tty, struct serial_struct *ss)
 		if ((ss->baud_base != state->baud_base) ||
 		    (close_delay != port->close_delay) ||
 		    (closing_wait != port->closing_wait) ||
-		    ((ss->flags & ~ASYNC_USR_MASK) !=
-		     (port->flags & ~ASYNC_USR_MASK))) {
-			tty_unlock(tty);
+		    ((ss->flags & ~ASYNC_USR_MASK) != (port->flags & ~ASYNC_USR_MASK)))
 			return -EPERM;
-		}
+
 		port->flags = ((port->flags & ~ASYNC_USR_MASK) |
 			       (ss->flags & ASYNC_USR_MASK));
 		state->custom_divisor = ss->custom_divisor;
 		goto check_and_exit;
 	}
 
-	if (ss->baud_base < 9600) {
-		tty_unlock(tty);
+	if (ss->baud_base < 9600)
 		return -EINVAL;
-	}
 
 	/*
 	 * OK, past this point, all the error checking has been done.
@@ -974,10 +972,10 @@ static int set_serial_info(struct tty_struct *tty, struct serial_struct *ss)
 				dev_warn_ratelimited(tty->dev, "use of SPD flags is deprecated\n");
 			change_speed(tty, state, NULL);
 		}
-	} else
-		retval = rs_startup(tty, state);
-	tty_unlock(tty);
-	return retval;
+		return 0;
+	}
+
+	return rs_startup(tty, state);
 }
 
 /*
@@ -1228,33 +1226,35 @@ static void rs_close(struct tty_struct *tty, struct file * filp)
 	if (tty_port_close_start(port, tty, filp) == 0)
 		return;
 
-	/*
-	 * At this point we stop accepting input.  To do this, we
-	 * disable the receive line status interrupts, and tell the
-	 * interrupt driver to stop checking the data ready bit in the
-	 * line status register.
-	 */
-	state->read_status_mask &= ~UART_LSR_DR;
-	if (tty_port_initialized(port)) {
-	        /* disable receive interrupts */
-	        amiga_custom.intena = IF_RBF;
-		mb();
-		/* clear any pending receive interrupt */
-		amiga_custom.intreq = IF_RBF;
-		mb();
-
+	scoped_guard(mutex, &port->mutex) {
 		/*
-		 * Before we drop DTR, make sure the UART transmitter
-		 * has completely drained; this is especially
-		 * important if there is a transmit FIFO!
+		 * At this point we stop accepting input.  To do this, we
+		 * disable the receive line status interrupts, and tell the
+		 * interrupt driver to stop checking the data ready bit in the
+		 * line status register.
 		 */
-		rs_wait_until_sent(tty, state->timeout);
+		state->read_status_mask &= ~UART_LSR_DR;
+		if (tty_port_initialized(port)) {
+			/* disable receive interrupts */
+			amiga_custom.intena = IF_RBF;
+			mb();
+			/* clear any pending receive interrupt */
+			amiga_custom.intreq = IF_RBF;
+			mb();
+
+			/*
+			 * Before we drop DTR, make sure the UA
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__set_current_state`
- 外部函数：`capable`
- 外部函数：`clear_bit`
- 外部函数：`d`
- 外部函数：`defined`
- 外部函数：`dev_warn_ratelimited`
- 外部函数：`free_irq`
- 外部函数：`jiffies_to_msecs`
- 外部函数：`kfree`
- 外部函数：`kzalloc`
- 外部函数：`local_irq_restore`
- 外部函数：`local_irq_save`
- 外部函数：`mb`
- 外部函数：`min_t`
- 外部函数：`msecs_to_jiffies`
- 外部函数：`msleep_interruptible`
- 外部函数：`printk`
- 外部函数：`request_irq`
- 外部函数：`set_bit`
- 外部函数：`signal_pending`
- 外部函数：`time_after`
- 外部函数：`tty_get_baud_rate`
- 外部函数：`tty_hangup`
- 外部函数：`tty_ldisc_flush`
- 外部函数：`tty_lock`
- 外部函数：`tty_port_block_til_ready`
- 外部函数：`tty_port_check_carrier`
- 外部函数：`tty_port_close_end`
- 外部函数：`tty_port_close_start`
- 外部函数：`tty_port_cts_enabled`
- 外部函数：`tty_port_initialized`
- 外部函数：`tty_port_set_active`
- 外部函数：`tty_port_set_check_carrier`
- 外部函数：`tty_port_set_cts_flow`
- 外部函数：`tty_port_set_initialized`
- 外部函数：`tty_unlock`
- 外部函数：`tty_wakeup`
- 外部函数：`wake_up_interruptible`
- 大写宏：`ASYNC_CLOSING_WAIT_NONE`
- 大写宏：`ASYNC_HARDPPS_CD`
- 大写宏：`ASYNC_SPD_CUST`
- 大写宏：`ASYNC_SPD_MASK`
- 大写宏：`ASYNC_USR_MASK`
- 大写宏：`CAP_SYS_ADMIN`
- 大写宏：`CBAUD`
- 大写宏：`CLOCAL`
- 大写宏：`CMSPAR`
- 大写宏：`CREAD`
- 大写宏：`CRTSCTS`
- 大写宏：`CSTOPB`
- 大写宏：`CTS`
- 大写宏：`C_BAUD`
- 大写宏：`C_HUPCL`
- 大写宏：`DCD`
- 大写宏：`DTR`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`EPERM`
- 大写宏：`FIFO`
- 大写宏：`FIXME`
- 大写宏：`GFP_KERNEL`
- 大写宏：`IER`
- 大写宏：`IER_MSI`
- 大写宏：`IF_RBF`
- 大写宏：`IF_SETCLR`
- 大写宏：`IF_TBE`
- 大写宏：`IRQ`
- 大写宏：`IRQ_AMIGA_VERTB`
- 大写宏：`IRQ_HANDLED`
- 大写宏：`I_BRKINT`
- 大写宏：`I_IGNBRK`
- 大写宏：`I_IGNPAR`
- 大写宏：`I_INPCK`
- 大写宏：`I_PARMRK`
- 大写宏：`MCR`
- 大写宏：`MSI`
- 大写宏：`NIST`
- 大写宏：`NULL`
- 大写宏：`PAGE_SIZE`
- 大写宏：`PARENB`
- 大写宏：`PARODD`
- 大写宏：`PCTS`
- 大写宏：`SERIAL_DEBUG_FLOW`
- 大写宏：`SERIAL_DEBUG_INTR`
- 大写宏：`SERIAL_DEBUG_OPEN`
- 大写宏：`SERIAL_DEBUG_RS_WAIT_UNTIL_SENT`
- 大写宏：`SPD`
- 大写宏：`TASK_RUNNING`
- 大写宏：`TBD`
- 大写宏：`TTY_IO_ERROR`
- 大写宏：`UART`
- 大写宏：`UART_IER_MSI`
- 大写宏：`UART_IER_THRI`
- 大写宏：`UART_LCR_EPAR`
- 大写宏：`UART_LCR_PARITY`
- 大写宏：`UART_LCR_SPAR`
- 大写宏：`UART_LSR_BI`
- 大写宏：`UART_LSR_DR`
- 大写宏：`UART_LSR_FE`
- 大写宏：`UART_LSR_OE`
- 大写宏：`UART_LSR_PE`
- 大写宏：`VBL`
- 外部类型：`Add`
- 外部类型：`As`
- 外部类型：`At`
- 外部类型：`Before`
- 外部类型：`Byte`
- 外部类型：`Characters`
- 外部类型：`Clear`
- 外部类型：`Determine`
- 外部类型：`Disable`
- 外部类型：`Does`
- 外部类型：`Enable`
- 外部类型：`For`
- 外部类型：`Free`
- 外部类型：`Hence`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Interrupt`
- 外部类型：`Modem`
- 外部类型：`Note`
- 外部类型：`Register`
- 外部类型：`Rx`
- 外部类型：`Set`
- 外部类型：`Shutting`
- 外部类型：`So`
- 外部类型：`Special`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Tx`
- 外部类型：`Will`
- 外部类型：`async_icount`
- 外部类型：`circ_buf`
- 外部类型：`irqreturn_t`
- 外部类型：`ktermios`
- 外部类型：`tty_port`
- 外部类型：`tty_struct`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-9eccbf919e` → 本草稿移入 `cases/defect/auto-linux-9eccbf919e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
