# auto-linux-1c72a6d470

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
| 外部依赖数（dep_count） | 87 |
| 编译错误数（gcc syntax-only） | 194（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8561eff870a7fdd00d8b29d410dcc2ec6ec08221 (https://github.com/torvalds/linux/commit/8561eff870a7fdd00d8b29d410dcc2ec6ec08221)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 347；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8561eff870a7fdd00d8b29d410dcc2ec6ec08221 Merge tag 'usb-7.5-rc1' of git://git.kernel.org/pub/scm/linux/kernel/git/gregkh/usb :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -128,6 +128,8 @@ struct tbstream_ring {
  * @index: Unique identifier for the character device
  * @in_hopid: In HopID
  * @out_hopid: Out HopID
+ * @in_hopid_alloc: Allocated @in_hopid, %0 if not allocated
+ * @out_hopid_alloc: Allocated @out_hopid, %0 if not allocated
  * @ring_size: Size of the rings
  * @throttling: Interrupt throttling rate in ns
  * @busy_poll: Instead of interrupts, busy poll the rings
@@ -145,6 +147,11 @@ struct tbstream_ring {
  * @close_received is used on write side to notify the writer that the
  * other side sent CLOSE. @closed on the other hand is used on the read
  * side to make read(2) return EOF to the caller.
+ *
+ * @in_hopid and @out_hopid are the values configured by the user and
+ * stay (except %-1 which will be replaced by an automatically allocated
+ * HopID). @in_hopid_alloc and @out_hopid_alloc are the currently
+ * allocated values based on those.
  */
 struct tbstream_dev {
 	struct config_group group;
@@ -154,6 +161,8 @@ struct tbstream_dev {
 	int index;
 	int in_hopid;
 	int out_hopid;
+	int in_hopid_alloc;
+	int out_hopid_alloc;
 	unsigned int ring_size;
 	unsigned int throttling;
 	bool busy_poll;
@@ -188,6 +197,83 @@ struct tbstream_group {
 	struct list_head dev_list;
 };
 
+/**
+ * struct tbstream_coupling_host - One of the two hosts of a coupling group
+ * @name: Name of the stream service connecting to the host
+ * @stream: The stream if the host is connected, %NULL otherwise
+ */
+struct tbstream_coupling_host {
+	const char *name;
+	struct tbstream *stream;
+};
+
+/**
+ * struct tbstream_coupling_side - One side of a coupling
+ * @group: ConfigFS group, named after the service of that side
+ * @coupling: Coupling this side belongs to
+ * @host: Host this side is facing
+ * @in_hopid: HopID the host on this side uses to send packets to us
+ * @out_hopid: HopID we use to send packets to the host on this side
+ * @in_hopid_alloc: Allocated @in_hopid, %0 if not allocated
+ * @out_hopid_alloc: Allocated @out_hopid, %0 if not allocated
+ */
+struct tbstream_coupling_side {
+	struct config_group group;
+	struct tbstream_coupling *coupling;
+	const struct tbstream_coupling_host *host;
+	int in_hopid;
+	int out_hopid;
+	int in_hopid_alloc;
+	int out_hopid_alloc;
+};
+
+/**
+ * struct tbstream_coupling - Coupled stream between two other hosts
+ * @group: ConfigFS group for the coupling, named after the stream
+ * @cg: Coupling group this coupling belongs to
+ * @side_a: Side facing &tbstream_coupling_group.host_a
+ * @side_b: Side facing &tbstream_coupling_group.host_b
+ * @enabled: The tunnel has been established
+ * @list: Couplings are linked through this in @cg->coupling_list
+ *
+ * This is the ConfigFS directory for a single stream that is forwarded
+ * between the two hosts of @cg. Protected by @cg->lock.
+ */
+struct tbstream_coupling {
+	struct config_group group;
+	struct tbstream_coupling_group *cg;
+	struct tbstream_coupling_side side_a;
+	struct tbstream_coupling_side side_b;
+	bool enabled;
+	struct list_head list;
+};
+
+/**
+ * struct tbstream_coupling_group - ConfigFS group for a pair of connections
+ * @group: ConfigFS group
+ * @host_a: Host named by the first half of the group name
+ * @host_b: Host named by the second half of the group name
+ * @lock: Lock protecting this structure and the couplings below it. May be
+ *	  held while taking &tb.lock so must not be taken the other way
+ *	  around.
+ * @coupling_list: List of couplings
+ * @list: Coupling groups are linked through this in @tbstream_coupling_list
+ *
+ * This is the ConfigFS directory for a pair of connections to two other
+ * hosts. There can be several &struct tbstream_coupling linked through
+ * @coupling_list. When a host is not connected the configuration below
+ * @coupling_list is kept until it comes back. Reference count managed
+ * through @group.
+ */
+struct tbstream_coupling_group {
+	struct config_group group;
+	struct tbstream_coupling_host host_a;
+	struct tbstream_coupling_ho
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`config_item_name`
- 外部函数：`container_of`
- 外部函数：`dev_dbg`
- 外部函数：`guard`
- 外部函数：`ida_free`
- 外部函数：`kfree`
- 外部函数：`kref_get`
- 外部函数：`kref_put`
- 外部函数：`put`
- 外部函数：`read`
- 外部函数：`tb_property_add_dir`
- 外部函数：`tb_property_add_immediate`
- 外部函数：`tb_property_copy_dir`
- 外部函数：`tb_property_create_dir`
- 外部函数：`tb_property_find`
- 外部函数：`tb_property_free_dir`
- 外部函数：`tb_property_remove`
- 外部函数：`tb_service_parent`
- 外部函数：`tb_service_properties_changed`
- 外部函数：`tb_service_put`
- 外部函数：`tb_xdomain_disable_paths`
- 外部函数：`tb_xdomain_enable_paths`
- 外部函数：`tb_xdomain_release_in_hopid`
- 外部函数：`tb_xdomain_release_out_hopid`
- 外部函数：`tbstream_get`
- 外部函数：`typeof`
- 外部函数：`uuid_gen`
- 大写宏：`CLOSE`
- 大写宏：`DEFINE_MUTEX`
- 大写宏：`EINVAL`
- 大写宏：`ENOMEM`
- 大写宏：`ENXIO`
- 大写宏：`EOF`
- 大写宏：`LIST_HEAD`
- 大写宏：`NULL`
- 大写宏：`TB_PROPERTY_TYPE_DIRECTORY`
- 大写宏：`TB_PROPERTY_TYPE_VALUE`
- 外部类型：`Add`
- 外部类型：`HopID`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Instead`
- 外部类型：`Interrupt`
- 外部类型：`Is`
- 外部类型：`Out`
- 外部类型：`Reference`
- 外部类型：`Serializes`
- 外部类型：`Size`
- 外部类型：`Stream`
- 外部类型：`Unique`
- 外部类型：`config_group`
- 外部类型：`kref`
- 外部类型：`list_head`
- 外部类型：`tb_property`
- 外部类型：`tb_property_dir`
- 外部类型：`tb_service`
- 外部类型：`tb_xdomain`
- 外部类型：`uuid_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-1c72a6d470` → 本草稿移入 `cases/defect/auto-linux-1c72a6d470/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
