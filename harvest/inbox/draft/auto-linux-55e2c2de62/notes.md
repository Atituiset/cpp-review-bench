# auto-linux-55e2c2de62

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#8561eff870a7fdd00d8b29d410dcc2ec6ec08221](https://github.com/torvalds/linux/commit/8561eff870a7fdd00d8b29d410dcc2ec6ec08221) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 36 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8561eff870a7fdd00d8b29d410dcc2ec6ec08221 (https://github.com/torvalds/linux/commit/8561eff870a7fdd00d8b29d410dcc2ec6ec08221)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 561；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8561eff870a7fdd00d8b29d410dcc2ec6ec08221 Merge tag 'usb-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/gregkh/usb :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -78,6 +78,9 @@ static int tb_service_probe(struct device *dev)
 	struct tb_service *svc = tb_to_service(dev);
 	struct tb_service_driver *driver;
 
+	if (READ_ONCE(tb_service_parent(svc)->tb->removing))
+		return -ENODEV;
+
 	driver = container_of(dev->driver, struct tb_service_driver, driver);
 
 	return driver->probe(svc);
@@ -491,6 +494,29 @@ int tb_domain_add(struct tb *tb, bool reset)
 	return ret;
 }
 
+static int unbind_service(struct device *dev, void *data)
+{
+	if (tb_is_service(dev))
+		device_release_driver(dev);
+	return 0;
+}
+
+static int unbind_services(struct device *dev, void *data)
+{
+	struct tb_xdomain *xd;
+	const struct tb *tb = data;
+
+	xd = tb_to_xdomain(dev);
+	if (xd && xd->tb == tb) {
+		scoped_guard(mutex, &xd->lock)
+			xd->removing = true;
+		cancel_work_sync(&xd->services_work);
+		device_for_each_child_reverse(&xd->dev, NULL, unbind_service);
+	}
+
+	return 0;
+}
+
 /**
  * tb_domain_remove() - Removes and releases a domain
  * @tb: Domain to remove
@@ -500,6 +526,13 @@ int tb_domain_add(struct tb *tb, bool reset)
  */
 void tb_domain_remove(struct tb *tb)
 {
+	WRITE_ONCE(tb->removing, true);
+	/*
+	 * Unbind service drivers now so they can do their cleanup with
+	 * the working control channel.
+	 */
+	bus_for_each_dev(&tb_bus_type, NULL, tb, unbind_services);
+
 	mutex_lock(&tb->lock);
 	if (tb->cm_ops->stop)
 		tb->cm_ops->stop(tb);
@@ -508,6 +541,7 @@ void tb_domain_remove(struct tb *tb)
 	mutex_unlock(&tb->lock);
 
 	flush_workqueue(tb->wq);
+	tb_domain_unregister_unplugged_xdomains(tb);
 
 	if (tb->cm_ops->deinit)
 		tb->cm_ops->deinit(tb);
@@ -545,20 +579,21 @@ int tb_domain_suspend_noirq(struct tb *tb)
 /**
  * tb_domain_resume_noirq() - Resume a domain
  * @tb: Domain to resume
+ * @hibernate: Are we resuming from hibernation
  *
  * Re-starts the control channel, and resumes all devices connected to
  * the domain.
  *
  * Return: %0 on success, negative errno otherwise.
  */
-int tb_domain_resume_noirq(struct tb *tb)
+int tb_domain_resume_noirq(struct tb *tb, bool hibernate)
 {
 	int ret = 0;
 
 	mutex_lock(&tb->lock);
 	tb_ctl_start(tb->ctl);
 	if (tb->cm_ops->resume_noirq)
-		ret = tb->cm_ops->resume_noirq(tb);
+		ret = tb->cm_ops->resume_noirq(tb, hibernate);
 	mutex_unlock(&tb->lock);
 
 	return ret;
@@ -762,59 +797,69 @@ int tb_domain_disconnect_pcie_paths(struct tb *tb)
 /**
  * tb_domain_approve_xdomain_paths() - Enable DMA paths for XDomain
  * @tb: Domain enabling the DMA paths
- * @xd: XDomain DMA paths are created to
- * @transmit_path: HopID we are using to send out packets
- * @transmit_ring: DMA ring used to send out packets
- * @receive_path: HopID the other end is using to send packets to us
- * @receive_ring: DMA ring used to receive packets from @receive_path
+ * @xd_a: XDomain DMA paths are created to
+ * @a_in_hopid: HopID @xd_a is using to send packets to us
+ * @a_out_hopid: HopID we are using to send packets to @xd_a
+ * @xd_b: The other end of the DMA paths or %NULL if it is the host
+ *	  interface. In the latter case @b_in_hopid and @b_out_hopid are
+ *	  the DMA ring numbers used to send and receive the packets.
+ * @b_in_hopid: HopID @xd_b is using to send packets to us
+ * @b_out_hopid: HopID we are using to send packets to @xd_b
  *
- * Calls connection manager specific method to enable DMA paths to the
- * XDomain in question.
+ * Calls connection manager specific method to enable DMA paths between the
+ * two ends. Passing %-1 as HopID of a direction leaves that direction out.
  *
  * Return:
  * * %0 - On success.
- * * %-ENOTSUPP - If the connection manager implementation does not support
- *   XDomains.
+ * * %-EOPNOTSUPP - If the connection manager implementation does not support
+ *		    XDomains.
  * * Negative errno - An error occurred.
  */
-int tb_domain_approve_xdomain_paths(struct tb *tb, struct tb_xdomain *xd,
-				    int transmit_path, int transmit_ring,
-				    int receive_path, int receive_ring)
+int tb_domain_approve_xdomain_paths
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`approve_xdomain_paths`
- 外部函数：`container_of`
- 外部函数：`deinit`
- 外部函数：`disconnect_xdomain_paths`
- 外部函数：`flush_workqueue`
- 外部函数：`mutex_lock`
- 外部函数：`mutex_unlock`
- 外部函数：`probe`
- 外部函数：`resume_noirq`
- 外部函数：`stop`
- 外部函数：`tb_ctl_start`
- 外部函数：`tb_to_service`
- 外部函数：`tb_to_xdomain`
- 外部函数：`tb_xdomain_disable_all_paths`
- 大写宏：`DMA`
- 大写宏：`ENOTSUPP`
- 外部类型：`An`
- 外部类型：`Calls`
- 外部类型：`Disable`
- 外部类型：`Domain`
- 外部类型：`Enable`
- 外部类型：`HopID`
- 外部类型：`If`
- 外部类型：`Negative`
- 外部类型：`On`
- 外部类型：`Re`
- 外部类型：`Removes`
- 外部类型：`Resume`
- 外部类型：`Return`
- 外部类型：`XDomain`
- 外部类型：`XDomains`
- 外部类型：`device`
- 外部类型：`tb`
- 外部类型：`tb_service`
- 外部类型：`tb_service_driver`
- 外部类型：`tb_xdomain`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-55e2c2de62` → 本草稿移入 `cases/defect/auto-linux-55e2c2de62/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
