# auto-postgres-e619843eba

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#2e203d3239cbce372f5aa4b69a4971285c1e6c3b](https://github.com/postgres/postgres/commit/2e203d3239cbce372f5aa4b69a4971285c1e6c3b) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2e203d3239cbce372f5aa4b69a4971285c1e6c3b (https://github.com/postgres/postgres/commit/2e203d3239cbce372f5aa4b69a4971285c1e6c3b)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 1（原始 PR diff 行 244；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2e203d3239cbce372f5aa4b69a4971285c1e6c3b Remove redundant spinlock code for ARM. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -231,26 +231,10 @@ spin_delay(void)
 
 
 /*
- * On ARM and ARM64, we use __sync_lock_test_and_set(int *, int) if available.
- *
- * We use the int-width variant of the builtin because it works on more chips
- * than other widths.
+ * For ARM/ARM64, we use the "no platform-specific knowledge" flavors below,
+ * which use __sync_lock_test_and_set() and friends.  However, we do use a
+ * custom TAS_SPIN() and SPIN_DELAY() for ARM64.
  */
-#if defined(__arm__) || defined(__aarch64__)
-#ifdef HAVE_GCC__SYNC_INT32_TAS
-
-#define TAS(lock) tas(lock)
-
-typedef int slock_t;
-
-static inline int
-tas(volatile slock_t *lock)
-{
-	return __sync_lock_test_and_set(lock, 1);
-}
-
-#define S_UNLOCK(lock) __sync_lock_release(lock)
-
 #if defined(__aarch64__)
 
 /*
@@ -274,8 +258,6 @@ spin_delay(void)
 }
 
 #endif	 /* __aarch64__ */
-#endif	 /* HAVE_GCC__SYNC_INT32_TAS */
-#endif	 /* __arm__ || __aarch64__ */
 
 
 /* S/390 and S/390x Linux (32- and 64-bit zSeries) */
@@ -513,7 +495,6 @@ do \
  * provides __sync_lock_test_and_set(), use that.  Prefer the int-width
  * version over the char-width version if we have both, on the rather dubious
  * grounds that that's known to be more likely to work in the ARM ecosystem.
- * (But we dealt with ARM above.)
  */
 #if !defined(TAS)
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__sync_lock_release`
- 外部函数：`__sync_lock_test_and_set`
- 外部函数：`defined`
- 大写宏：`ARM`
- 大写宏：`ARM64`
- 大写宏：`HAVE_GCC__SYNC_INT32_TAS`
- 外部类型：`But`
- 外部类型：`On`
- 外部类型：`Prefer`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-e619843eba` → 本草稿移入 `cases/defect/auto-postgres-e619843eba/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
