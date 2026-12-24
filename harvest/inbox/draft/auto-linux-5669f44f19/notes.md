# auto-linux-5669f44f19

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#92d0bdc2a407ff027f88b164da9cfff971310b88](https://github.com/torvalds/linux/commit/92d0bdc2a407ff027f88b164da9cfff971310b88) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 99 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #92d0bdc2a407ff027f88b164da9cfff971310b88 (https://github.com/torvalds/linux/commit/92d0bdc2a407ff027f88b164da9cfff971310b88)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 251；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 92d0bdc2a407ff027f88b164da9cfff971310b88 Merge tag 'timers-core-2026-12-23' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -21,9 +21,11 @@
 #include <linux/alarmtimer.h>
 #include <linux/mutex.h>
 #include <linux/platform_device.h>
+#include <linux/pm-trace.h>
 #include <linux/posix-timers.h>
 #include <linux/workqueue.h>
 #include <linux/freezer.h>
+#include <linux/suspend.h>
 #include <linux/compat.h>
 #include <linux/module.h>
 #include <linux/time_namespace.h>
@@ -41,52 +43,50 @@
  * @get_ktime:		Function to read the time correlating to the base
  * @get_timespec:	Function to read the namespace time correlating to the base
  * @base_clockid:	clockid for the base
+ * @freezer_expires:	Earliest expiry per alarm type of the clock_nanosleep()
+ *			calls which the freezer interrupted, KTIME_MAX if none
  */
 static struct alarm_base {
 	spinlock_t		lock;
 	struct timerqueue_head	timerqueue;
 	ktime_t			(*get_ktime)(void);
 	void			(*get_timespec)(struct timespec64 *tp);
 	clockid_t		base_clockid;
+	ktime_t			freezer_expires;
 } alarm_bases[ALARM_NUMTYPE];
 
-#if defined(CONFIG_POSIX_TIMERS) || defined(CONFIG_RTC_CLASS)
-/* freezer information to handle clock_nanosleep triggered wakeups */
-static enum alarmtimer_type freezer_alarmtype;
-static ktime_t freezer_expires;
-static ktime_t freezer_delta;
-static DEFINE_SPINLOCK(freezer_delta_lock);
-#endif
-
 #ifdef CONFIG_RTC_CLASS
-/* rtc timer and device for setting alarm wakeups at suspend */
-static struct rtc_timer		rtctimer;
-static struct rtc_device	*rtcdev;
-static DEFINE_SPINLOCK(rtcdev_lock);
+/**
+ * struct rtc_wakeup - State for waking the system from suspend on alarms
+ * @rtc:	RTC programmed on suspend, NULL if none
+ * @timer:	RTC timer started on suspend
+ * @alarm_dev:	Pointer to the alarmtimer (platform) device
+ */
+struct rtc_wakeup {
+	struct rtc_device	*rtc;
+	struct rtc_timer	timer;
+	struct device		*alarm_dev;
+};
+
+static struct rtc_wakeup wakeup_ctl;
 
 /**
- * alarmtimer_get_rtcdev - Return selected rtcdevice
+ * alarmtimer_has_rtcdev - Check whether an RTC can wake the system for alarms
  *
- * This function returns the rtc device to use for wakealarms.
+ * Return: True when alarmtimer has an RTC to program on suspend
  */
-struct rtc_device *alarmtimer_get_rtcdev(void)
+bool alarmtimer_has_rtcdev(void)
 {
-	struct rtc_device *ret;
-
-	guard(spinlock_irqsave)(&rtcdev_lock);
-	ret = rtcdev;
-
-	return ret;
+	return !!READ_ONCE(wakeup_ctl.rtc);
 }
-EXPORT_SYMBOL_GPL(alarmtimer_get_rtcdev);
+EXPORT_SYMBOL_GPL(alarmtimer_has_rtcdev);
 
 static int alarmtimer_rtc_add_device(struct device *dev)
 {
 	struct rtc_device *rtc = to_rtc_device(dev);
 	struct platform_device *pdev;
-	int ret = 0;
 
-	if (rtcdev)
+	if (wakeup_ctl.rtc)
 		return -EBUSY;
 
 	if (!test_bit(RTC_FEATURE_ALARM, rtc->features))
@@ -96,28 +96,28 @@ static int alarmtimer_rtc_add_device(struct device *dev)
 
 	pdev = platform_device_register_data(dev, "alarmtimer",
 					     PLATFORM_DEVID_AUTO, NULL, 0);
-	if (!IS_ERR(pdev))
-		device_init_wakeup(&pdev->dev, true);
-
-	scoped_guard(spinlock_irqsave, &rtcdev_lock) {
-		if (!IS_ERR(pdev) && !rtcdev && try_module_get(rtc->owner)) {
-			rtcdev = rtc;
-			vdso_time_enable_alarmclock();
-			/* hold a reference so it doesn't go away */
-			get_device(dev);
-			pdev = NULL;
-		} else {
-			ret = -1;
-		}
+	if (IS_ERR(pdev))
+		return PTR_ERR(pdev);
+
+	if (!try_module_get(rtc->owner)) {
+		platform_device_unregister(pdev);
+		return -1;
 	}
 
-	platform_device_unregister(pdev);
-	return ret;
+	device_init_wakeup(&pdev->dev, true);
+	WRITE_ONCE(wakeup_ctl.rtc, rtc);
+	vdso_time_enable_alarmclock();
+	/* Hold a reference so it doesn't go away */
+	get_device(dev);
+	/* Store it for the PM notifier check */
+	WRITE_ONCE(wakeup_ctl.alarm_dev, &pdev->dev);
+
+	return 0;
 }
 
 static inline void alarmtimer_rtc_timer_init(void)
 {
-	rtc_timer_init(&rtctimer, NULL, NULL);
+	rtc_timer_init(&wakeup_ctl.timer, NULL, NULL);
 }
 
 static struct class_interface alarmtimer_rtc_interface = {
@@ -175,7 +175,6 @@ static void alarmtimer_dequeue(struct alarm_base *base, struct alarm *al
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`class_interface_register`
- 外部函数：`class_interface_unregister`
- 外部函数：`defined`
- 外部函数：`device_init_wakeup`
- 外部函数：`get_device`
- 外部函数：`get_ktime`
- 外部函数：`guard`
- 外部函数：`ktime_add`
- 外部函数：`ktime_sub`
- 外部函数：`ktime_t`
- 外部函数：`ktime_to_ns`
- 外部函数：`platform_device_register_data`
- 外部函数：`platform_device_unregister`
- 外部函数：`pm_wakeup_event`
- 外部函数：`rtc_bound_alarmtime`
- 外部函数：`rtc_read_time`
- 外部函数：`rtc_timer_cancel`
- 外部函数：`rtc_timer_init`
- 外部函数：`rtc_timer_start`
- 外部函数：`rtc_tm_to_ktime`
- 外部函数：`test_bit`
- 外部函数：`timerqueue_add`
- 外部函数：`timerqueue_del`
- 外部函数：`timerqueue_getnext`
- 外部函数：`timerqueue_init`
- 外部函数：`to_rtc_device`
- 外部函数：`trace_alarmtimer_suspend`
- 外部函数：`try_module_get`
- 外部函数：`vdso_time_enable_alarmclock`
- 外部函数：`void`
- 大写宏：`ALARMTIMER_STATE_ENQUEUED`
- 大写宏：`ALARMTIMER_STATE_INACTIVE`
- 大写宏：`ALARM_NUMTYPE`
- 大写宏：`CONFIG_POSIX_TIMERS`
- 大写宏：`CONFIG_RTC_CLASS`
- 大写宏：`DEFINE_SPINLOCK`
- 大写宏：`EBUSY`
- 大写宏：`EXPORT_SYMBOL_GPL`
- 大写宏：`IS_ERR`
- 大写宏：`MSEC_PER_SEC`
- 大写宏：`NSEC_PER_SEC`
- 大写宏：`NULL`
- 大写宏：`PLATFORM_DEVID_AUTO`
- 大写宏：`RTC_FEATURE_ALARM`
- 外部类型：`Find`
- 外部类型：`Function`
- 外部类型：`Handles`
- 外部类型：`If`
- 外部类型：`Return`
- 外部类型：`Set`
- 外部类型：`Setup`
- 外部类型：`Suspend`
- 外部类型：`This`
- 外部类型：`alarm`
- 外部类型：`alarmtimer_type`
- 外部类型：`class_interface`
- 外部类型：`clockid_t`
- 外部类型：`device`
- 外部类型：`ktime_t`
- 外部类型：`platform_device`
- 外部类型：`rtc_device`
- 外部类型：`rtc_time`
- 外部类型：`rtc_timer`
- 外部类型：`spinlock_t`
- 外部类型：`timerqueue_head`
- 外部类型：`timerqueue_node`
- 外部类型：`timespec64`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-5669f44f19` → 本草稿移入 `cases/defect/auto-linux-5669f44f19/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
