# auto-linux-0708fbda75

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#266bb18a180c86e80a4f9fcccbb91cb3b15d1fa2](https://github.com/torvalds/linux/commit/266bb18a180c86e80a4f9fcccbb91cb3b15d1fa2) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #266bb18a180c86e80a4f9fcccbb91cb3b15d1fa2 (https://github.com/torvalds/linux/commit/266bb18a180c86e80a4f9fcccbb91cb3b15d1fa2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2438；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 266bb18a180c86e80a4f9fcccbb91cb3b15d1fa2 userfaultfd: remove the unused waken flag :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2435,7 +2435,6 @@ struct userfaultfd_wait_queue {
 	struct uffd_msg msg;
 	wait_queue_entry_t wq;
 	struct userfaultfd_ctx *ctx;
-	bool waken;
 };
 
 struct userfaultfd_wake_range {
@@ -2502,11 +2501,6 @@ static int userfaultfd_wake_function(wait_queue_entry_t *wq, unsigned mode,
 	if (len && (start > uwq->msg.arg.pagefault.address ||
 		    start + len <= uwq->msg.arg.pagefault.address))
 		goto out;
-	WRITE_ONCE(uwq->waken, true);
-	/*
-	 * The Program-Order guarantees provided by the scheduler
-	 * ensure uwq->waken is visible before the task is woken.
-	 */
 	ret = wake_up_state(wq->private, mode);
 	if (ret) {
 		/*
@@ -2904,7 +2898,6 @@ vm_fault_t handle_userfault(struct vm_fault *vmf, unsigned long reason)
 	uwq.msg = userfault_msg(vmf->address, vmf->real_address, vmf->flags,
 				reason, ctx->features);
 	uwq.ctx = ctx;
-	uwq.waken = false;
 
 	blocking_state = userfaultfd_get_blocking_state(vmf->flags);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memset`
- 外部函数：`task_pid_vnr`
- 外部函数：`wake_up_state`
- 大写宏：`BUILD_BUG_ON`
- 大写宏：`FAULT_FLAG_INTERRUPTIBLE`
- 大写宏：`FAULT_FLAG_KILLABLE`
- 大写宏：`FAULT_FLAG_WRITE`
- 大写宏：`MISSING`
- 大写宏：`TASK_INTERRUPTIBLE`
- 大写宏：`TASK_KILLABLE`
- 大写宏：`TASK_UNINTERRUPTIBLE`
- 大写宏：`UFFD_EVENT_PAGEFAULT`
- 大写宏：`UFFD_FEATURE_EXACT_ADDRESS`
- 大写宏：`UFFD_FEATURE_THREAD_ID`
- 大写宏：`UFFD_PAGEFAULT_FLAG_MINOR`
- 大写宏：`UFFD_PAGEFAULT_FLAG_RWP`
- 大写宏：`UFFD_PAGEFAULT_FLAG_WP`
- 大写宏：`UFFD_PAGEFAULT_FLAG_WRITE`
- 大写宏：`VM_UFFD_MINOR`
- 大写宏：`VM_UFFD_RWP`
- 大写宏：`VM_UFFD_WP`
- 大写宏：`WRITE_ONCE`
- 外部类型：`Must`
- 外部类型：`Neither`
- 外部类型：`Order`
- 外部类型：`Otherwise`
- 外部类型：`Program`
- 外部类型：`Separately`
- 外部类型：`The`
- 外部类型：`These`
- 外部类型：`uffd_msg`
- 外部类型：`userfaultfd_ctx`
- 外部类型：`wait_queue_entry_t`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-0708fbda75` → 本草稿移入 `cases/defect/auto-linux-0708fbda75/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
