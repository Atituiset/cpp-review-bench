# auto-postgres-14a6f3669e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#51965055b6a9581cb3585585a858b29825b4030b](https://github.com/postgres/postgres/commit/51965055b6a9581cb3585585a858b29825b4030b) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 32 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #51965055b6a9581cb3585585a858b29825b4030b (https://github.com/postgres/postgres/commit/51965055b6a9581cb3585585a858b29825b4030b)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 51965055b6a9581cb3585585a858b29825b4030b Use unlocked test before test-and-set in TAS_SPIN() by default. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -38,10 +38,10 @@
  *
  *	int TAS_SPIN(slock_t *lock)
  *		Like TAS(), but this version is used when waiting for a lock
- *		previously found to be contended.  By default, this is the
- *		same as TAS(), but on some architectures it's better to poll a
- *		contended lock using an unlocked instruction and retry the
- *		atomic test-and-set only when it appears free.
+ *		previously found to be contended.  By default, this polls a
+ *		contended lock using an unlocked instruction and retries the atomic
+ *		test-and-set only when it appears free.  On some architectures, it
+ *		may be better to override this to be the same as TAS().
  *
  *	TAS() and TAS_SPIN() are NOT part of the API, and should never be called
  *	directly.  A platform must provide either S_LOCK() or a TAS() for the
@@ -124,18 +124,6 @@ typedef unsigned char slock_t;
 
 #define TAS(lock) tas(lock)
 
-/*
- * On x86-64, it's a win to use a non-locking test before the xchg proper,
- * but only when spinning.  32-bit x86 uses the same approach, although it
- * has not been tested there.
- *
- * See also Implementing Scalable Atomic Locks for Multi-Core Intel(tm) EM64T
- * and IA32, by Michael Chynoweth and Mary R. Lee. As of this writing, it is
- * available at:
- * http://software.intel.com/en-us/articles/implementing-scalable-atomic-locks-for-multi-core-intel-em64t-and-ia32-architectures
- */
-#define TAS_SPIN(lock)    (*(lock) ? 1 : TAS(lock))
-
 static inline int
 tas(volatile slock_t *lock)
 {
@@ -169,16 +157,10 @@ spin_delay(void)
 /*
  * For ARM/ARM64, we use the "no platform-specific knowledge" flavors below,
  * which use __sync_lock_test_and_set() and friends.  However, we do use a
- * custom TAS_SPIN() and SPIN_DELAY() for ARM64.
+ * custom SPIN_DELAY() for ARM64.
  */
 #if defined(__aarch64__)
 
-/*
- * On ARM64, it's a win to use a non-locking test before the TAS proper.  It
- * may be a win on 32-bit ARM, too, but nobody's tested it yet.
- */
-#define TAS_SPIN(lock)	(*(lock) ? 1 : TAS(lock))
-
 #define SPIN_DELAY() spin_delay()
 
 static inline void
@@ -301,9 +283,6 @@ typedef unsigned int slock_t;
 
 #define TAS(lock) tas(lock)
 
-/* On PPC, it's a win to use a non-locking test before the lwarx */
-#define TAS_SPIN(lock)	(*(lock) ? 1 : TAS(lock))
-
 /*
  * The second operand of addi can hold a constant zero or a register number,
  * hence constraint "=&b" to avoid allocating r0.  "b" stands for "address
@@ -604,7 +583,7 @@ extern void s_unlock(volatile slock_t *lock);
  * so we only provide a default when there is a TAS to base it on.
  */
 #if !defined(TAS_SPIN) && defined(TAS)
-#define TAS_SPIN(lock)	TAS(lock)
+#define TAS_SPIN(lock)	(*(lock) ? 1 : TAS(lock))
 #endif	 /* ! TAS_SPIN && TAS */
 
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__sync_lock_test_and_set`
- 外部函数：`__volatile__`
- 外部函数：`defined`
- 大写宏：`API`
- 大写宏：`ARM`
- 大写宏：`ARM64`
- 大写宏：`EM64T`
- 大写宏：`IA32`
- 大写宏：`NOP`
- 大写宏：`NOT`
- 大写宏：`PAUSE`
- 大写宏：`PPC`
- 大写宏：`S_LOCK`
- 外部类型：`As`
- 外部类型：`Atomic`
- 外部类型：`By`
- 外部类型：`Chynoweth`
- 外部类型：`Core`
- 外部类型：`For`
- 外部类型：`However`
- 外部类型：`Implementing`
- 外部类型：`It`
- 外部类型：`Lee`
- 外部类型：`Like`
- 外部类型：`Locks`
- 外部类型：`Mary`
- 外部类型：`Michael`
- 外部类型：`Multi`
- 外部类型：`On`
- 外部类型：`Scalable`
- 外部类型：`See`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-14a6f3669e` → 本草稿移入 `cases/defect/auto-postgres-14a6f3669e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
