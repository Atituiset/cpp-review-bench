# auto-linux-f69ae40448

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#902b6b938e50b59e47d86d701f9ad36f24d57a48](https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #902b6b938e50b59e47d86d701f9ad36f24d57a48 (https://github.com/torvalds/linux/commit/902b6b938e50b59e47d86d701f9ad36f24d57a48)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 973；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 902b6b938e50b59e47d86d701f9ad36f24d57a48 Merge tag 'for-7.5/io_uring-20261221' of git://git.kernel.org/pub/scm/linux/kernel/git/axboe/linux :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -319,6 +319,7 @@ enum io_uring_op {
 	IORING_OP_PIPE,
 	IORING_OP_NOP128,
 	IORING_OP_URING_CMD128,
+	IORING_OP_COPY_FILE_RANGE,
 
 	/* this goes last, obviously */
 	IORING_OP_LAST,
@@ -342,6 +343,41 @@ enum io_uring_op {
  */
 #define IORING_FSYNC_DATASYNC	(1U << 0)
 
+/*
+ * sqe->waitid_flags
+ *
+ * IORING_WAITID_MULTISHOT	Stay armed and post a CQE for every child that
+ *				changes state, with IORING_CQE_F_MORE set while
+ *				armed. cqe->res is the size of the child state
+ *				passed back, which goes either in the CQE with
+ *				IORING_WAITID_CQE32, or as a siginfo_t in a
+ *				provided buffer with IOSQE_BUFFER_SELECT.
+ *				sqe->addr2 must not be set. Terminates on
+ *				error, including -ECHILD when there are no
+ *				children left and -ENOBUFS when out of buffers.
+ *				WNOWAIT is not supported.
+ * IORING_WAITID_CQE32		Pass back the child state in cqe->big_cqe as a
+ *				struct io_uring_waitid_info. Needs a ring with
+ *				IORING_SETUP_CQE32 or IORING_SETUP_CQE_MIXED,
+ *				and sqe->addr2 must not be set. For single
+ *				shot, ->pid is 0 if WNOHANG found no child.
+ * IORING_WAITID_RUSAGE		Pass back the rusage of the child as well. For
+ *				single shot, sqe->addr points to a struct
+ *				rusage. For multishot, it follows the siginfo_t
+ *				in the provided buffer. Can't be used with
+ *				IORING_WAITID_CQE32.
+ */
+#define IORING_WAITID_MULTISHOT		(1U << 0)
+#define IORING_WAITID_CQE32		(1U << 1)
+#define IORING_WAITID_RUSAGE		(1U << 2)
+
+struct io_uring_waitid_info {
+	__u32	pid;
+	__u32	uid;
+	__s32	status;
+	__s32	code;
+};
+
 /*
  * sqe->timeout_flags
  *
@@ -970,7 +1006,8 @@ struct io_uring_napi {
 
 	/* a io_uring_napi_op value */
 	__u8	opcode;
-	__u8	pad[2];
+	/* Zero selects the default busy-poll budget. */
+	__u16	busy_poll_budget;
 
 	/*
 	 * for IO_URING_NAPI_REGISTER_OP, it is a
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`IORING_OP_LAST`
- 大写宏：`IORING_OP_NOP128`
- 大写宏：`IORING_OP_PIPE`
- 大写宏：`IORING_OP_URING_CMD128`
- 大写宏：`IO_URING_NAPI_REGISTER_OP`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-linux-f69ae40448` → 本草稿移入 `cases/defect/auto-linux-f69ae40448/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
