# auto-linux-f5f158e6b0

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | torvalds/linux |
| 源 PR | [#2b51da20dc62934a4add515a59043002f2d31d96](https://github.com/torvalds/linux/commit/2b51da20dc62934a4add515a59043002f2d31d96) |
| 许可证 | GPL-2.0 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 33 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2b51da20dc62934a4add515a59043002f2d31d96 (https://github.com/torvalds/linux/commit/2b51da20dc62934a4add515a59043002f2d31d96)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 41（原始 PR diff 行 216；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2b51da20dc62934a4add515a59043002f2d31d96 Merge tag 'x86-urgent-2026-11-29' of git://git.kernel.org/pub/scm/linux/kernel/git/tip/tip :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -185,42 +185,39 @@
  *
  * The Safe-RET sequence is:
  *
- * CALL
- * LEA 8(%RSP), %RSP
- * RET
+ *	CALL	L1
+ * L1:	LEA	8(%RSP), %RSP
+ * L2:	RET
  *
- * The two CMPs below check whether RIP points to after the CALL or after the
- * LEA.
+ * The C equivalent of the ASM sequence below is:
  *
- * The LFENCE below is to address this particular speculation case:
+ *	if (ptr->RIP > L2)	// After RET?
+ *		goto done;
+ *	if (ptr->RIP < L1)	// Before LEA ?
+ *		goto done;
+ *	if (ptr->RIP == L1)	// At LEA ?
+ *		ptr->RSP += 8;	// Emulate LEA
+ *	tmp = *ptr->RSP;	// Read original return IP
+ *	ptr->RIP = tmp;		// Overwrite interrupt return IP
+ *	ptr->RSP += 8;		// Emulate RET
  *
- * 1. Userspace runs and poisons the BTB around the safe-RET routine
- *
- * 2. Userspace triggers some kind of exception
- *
- * 3. Kernel executes error_entry() and mis-speculates the branch into thinking
- *    it actually came from kernel space
- *
- * 4. The kernel then further mis-speculates that the exception occurred due
- *    to an interrupted safe-RET
- *
- * 5. The handle_interrupted_saferet() routine speculatively executes and
- *    speculatively does a safe-RET. But this is unsafe since it was never
- *    untrained.
- *
- * The LFENCE fixes this by ensuring step 5 is never reached speculatively.
- * Note that this LFENCE only occurs if safe-RET was actually interrupted (so
- * it's outside of the normal path).
+ * This ensures that this interrupt returns to the original return IP without
+ * resuming the interrupted safe-RET sequence.
  */
-#define __HANDLE_INTR_SAFERET(name, pt_regs)		\
-	cmpq	$(name), RIP+pt_regs;			\
-	jb	1f;					\
-	cmpq	$(name)+5, RIP+pt_regs;			\
-	ja	1f;					\
-	lfence;						\
-	leaq	pt_regs, %rdi;				\
-	call	handle_interrupted_saferet;		\
-	1:
+#define __FIXUP_INTR_SAFERET(name, ptr, rip_offs, rsp_offs)	\
+	cmpq	$(name)+5, rip_offs(ptr);			\
+	ja	2f;						\
+	cmpq	$(name), rip_offs(ptr);				\
+	jb	2f;						\
+	jne	1f;						\
+	addq	$8, rsp_offs(ptr);				\
+	1:;							\
+	movq	rsp_offs(ptr), %rdx;				\
+	movq	(%rdx), %rdx;					\
+	movq	%rdx, rip_offs(ptr);				\
+	addq	$8, rsp_offs(ptr);				\
+	2:
+
 
 #ifdef __ASSEMBLER__
 
@@ -305,7 +302,7 @@
 .macro CALL_UNTRAIN_RET
 #if defined(CONFIG_MITIGATION_UNRET_ENTRY) || defined(CONFIG_MITIGATION_SRSO)
 	ALTERNATIVE_2 "", "call entry_untrain_ret", X86_FEATURE_UNRET, \
-		          "call srso_alias_untrain_ret", X86_FEATURE_SRSO_ALIAS
+			  "call srso_alias_untrain_ret", X86_FEATURE_SRSO_ALIAS
 #endif
 .endm
 
@@ -339,12 +336,25 @@
 #define UNTRAIN_RET_FROM_CALL \
 	__UNTRAIN_RET X86_FEATURE_ENTRY_IBPB, __stringify(RESET_CALL_DEPTH_FROM_CALL)
 
-.macro HANDLE_INTR_SAFERET pt_regs
+.macro FIXUP_INTR_SAFERET pt_regs
 #ifdef CONFIG_MITIGATION_SRSO
 	ALTERNATIVE_2 "", \
-	__stringify(__HANDLE_INTR_SAFERET(srso_safe_ret, \pt_regs)), X86_FEATURE_SRSO, \
-	__stringify(__HANDLE_INTR_SAFERET(srso_alias_safe_ret, \pt_regs)), X86_FEATURE_SRSO_ALIAS
+	__stringify(__FIXUP_INTR_SAFERET(srso_safe_ret, \pt_regs, RIP+8, RSP+8)), X86_FEATURE_SRSO, \
+	__stringify(__FIXUP_INTR_SAFERET(srso_alias_safe_ret, \pt_regs, RIP+8, RSP+8)), X86_FEATURE_SRSO_ALIAS
+#endif
+.endm
 
+/*
+ * Note the offsets encoding below:
+ *
+ * The IRET frame at call site in asm_exc_nmi() starts at 8(%rsp) (NMI handler
+ * users %rdx as a temp var so it pushes it on the stack on entry).
+ */
+.macro FIXUP_NMI_INTR_SAFERET fptr
+#ifdef CONFIG_MITIGATION_SRSO
+	ALTERNATIVE_2 "", \
+	__stringify(__FIXUP_INTR_SAFERET(srso_safe_ret, \fptr, RIP-RIP+8, RSP-RIP+8)), X86_FEATURE_SRSO, \
+	__stringify(__FIXUP_INTR_SAFERET(srso_alias_safe_ret, \fptr, RIP-RIP+8, RSP-RIP+8)), X86_FEATURE_SRSO_ALIAS
 #endif
 .endm
 
@@ -681,7 +691,6 @@ static __always_inline void x86_idle_clear_cpu_buffers(void)
 
 void srso_safe_ret(void);
 void srso_alias_safe_ret(void);
-void handle_interrupted_saferet(struct pt_regs *regs);
 
 #endif /* __ASSEMBLER__ */
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__HANDLE_INTR_SAFERET`
- 外部函数：`__stringify`
- 外部函数：`defined`
- 外部函数：`error_entry`
- 外部函数：`handle_interrupted_saferet`
- 外部函数：`interrupted`
- 外部函数：`srso_alias_safe_ret`
- 外部函数：`srso_safe_ret`
- 大写宏：`ALTERNATIVE_2`
- 大写宏：`BTB`
- 大写宏：`CALL`
- 大写宏：`CALL_UNTRAIN_RET`
- 大写宏：`CONFIG_MITIGATION_SRSO`
- 大写宏：`CONFIG_MITIGATION_UNRET_ENTRY`
- 大写宏：`HANDLE_INTR_SAFERET`
- 大写宏：`LEA`
- 大写宏：`LFENCE`
- 大写宏：`PER_CPU_VAR`
- 大写宏：`RET`
- 大写宏：`RIP`
- 大写宏：`RSP`
- 大写宏：`X86_FEATURE_ENTRY_IBPB`
- 大写宏：`X86_FEATURE_SRSO`
- 大写宏：`X86_FEATURE_SRSO_ALIAS`
- 大写宏：`X86_FEATURE_UNRET`
- 外部类型：`But`
- 外部类型：`CMPs`
- 外部类型：`Kernel`
- 外部类型：`Note`
- 外部类型：`Safe`
- 外部类型：`The`
- 外部类型：`Userspace`
- 外部类型：`pt_regs`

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

1. 完成上面检查清单后评论 `/case accept auto-linux-f5f158e6b0` → 本草稿移入 `cases/defect/auto-linux-f5f158e6b0/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
