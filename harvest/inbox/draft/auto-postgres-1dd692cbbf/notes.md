# auto-postgres-1dd692cbbf

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#4c6dcb9dcc8257be784530cf70ce6decdfdf6966](https://github.com/postgres/postgres/commit/4c6dcb9dcc8257be784530cf70ce6decdfdf6966) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4c6dcb9dcc8257be784530cf70ce6decdfdf6966 (https://github.com/postgres/postgres/commit/4c6dcb9dcc8257be784530cf70ce6decdfdf6966)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4c6dcb9dcc8257be784530cf70ce6decdfdf6966 Add unconstify_pointee() :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1439,11 +1439,11 @@ typedef struct PGAlignedXLogBlock PGAlignedXLogBlock;
  * will fail.  In the C++ implementation, const_cast will error for
  * non-pointers.)
  *
- * Please note IT IS NOT SAFE to cast constness away if the result will ever
- * be modified (it would be undefined behaviour). Doing so anyway can cause
- * compiler misoptimizations or runtime crashes (modifying readonly memory).
- * It is only safe to use when the result will not be modified, but API
- * design or language restrictions prevent you from declaring that
+ * Please note IT IS NOT SAFE to modify an object through the result if the
+ * object itself was defined as const (it would be undefined behaviour).
+ * Doing so anyway can cause compiler misoptimizations or runtime crashes
+ * (modifying readonly memory).  These macros are meant for when API design
+ * or language restrictions prevent you from declaring the actual constness
  * (e.g. because a function returns both const and non-const variables).
  *
  * unconstify_constexpr is for contexts where a constant expression is
@@ -1454,15 +1454,28 @@ typedef struct PGAlignedXLogBlock PGAlignedXLogBlock;
  *
  * (An unvolatize_constexpr doesn't seem necessary, but it could be added if
  * required.)
+ *
+ * unconstify checks that expr has type "const underlying_type", with const
+ * prepended textually.  So the const binds to the base type spelled first,
+ * for example, unconstify(char **, x) casts a "const char **" to "char **".
+ * That means it cannot remove a const that qualifies a pointer type spelled
+ * with "*", as in "char *const *".  For that, use unconstify_pointee, which
+ * takes the pointed-to type and turns a "pointee_type const *" into a
+ * "pointee_type *".  For example, unconstify_pointee(char *, argv) casts a
+ * "char *const *" to "char **".
  */
 #if defined(__cplusplus)
 #define unconstify(underlying_type, expr) const_cast<underlying_type>(expr)
+#define unconstify_pointee(pointee_type, expr) const_cast<pointee_type *>(expr)
 #define unconstify_constexpr(underlying_type, expr) const_cast<underlying_type>(expr)
 #define unvolatize(underlying_type, expr) const_cast<underlying_type>(expr)
 #else							/* !__cplusplus */
 #define unconstify(underlying_type, expr) \
 	(StaticAssertVariableIsOfTypeMacro(expr, const underlying_type), \
 	 (underlying_type) (expr))
+#define unconstify_pointee(pointee_type, expr) \
+	(StaticAssertVariableIsOfTypeMacro(expr, pointee_type const *), \
+	 (pointee_type *) (expr))
 #define unvolatize(underlying_type, expr) \
 	(StaticAssertVariableIsOfTypeMacro(expr, volatile underlying_type), \
 	 (underlying_type) (expr))
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_Generic`
- 外部函数：`crashes`
- 外部函数：`defined`
- 外部函数：`modified`
- 外部函数：`unconstify`
- 外部函数：`unconstify_constexpr`
- 外部函数：`unvolatize`
- 大写宏：`API`
- 大写宏：`NOT`
- 大写宏：`SAFE`
- 外部类型：`An`
- 外部类型：`Doing`
- 外部类型：`In`
- 外部类型：`It`
- 外部类型：`Please`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-1dd692cbbf` → 本草稿移入 `cases/defect/auto-postgres-1dd692cbbf/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
