# auto-postgres-16825bae39

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#7eaddf0708e7dcf981f5d0a3f8403bb533890eef](https://github.com/postgres/postgres/commit/7eaddf0708e7dcf981f5d0a3f8403bb533890eef) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 2 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7eaddf0708e7dcf981f5d0a3f8403bb533890eef (https://github.com/postgres/postgres/commit/7eaddf0708e7dcf981f5d0a3f8403bb533890eef)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 3；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7eaddf0708e7dcf981f5d0a3f8403bb533890eef Update to latest Snowball release. :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1,12 +1,14 @@
 #include "snowball_runtime.h"
 
-static const struct SN_env default_SN_env;
-
 extern struct SN_env * SN_new_env(int alloc_size)
 {
     struct SN_env * z = (struct SN_env *) malloc(alloc_size);
     if (z == NULL) return NULL;
-    *z = default_SN_env;
+    /* This memset() will initialise z->p to all-bits-zero which (at least
+     * theoretically) may not be the NULL pointer representation, but that's OK
+     * as immediately afterwards we assign to z->p.
+     */
+    memset(z, 0, alloc_size);
     z->p = create_s();
     if (z->p == NULL) {
         SN_delete_env(z);
@@ -15,6 +17,14 @@ extern struct SN_env * SN_new_env(int alloc_size)
     return z;
 }
 
+/* This is used for the stemmer-specific *_create_env() for stemmers where
+ * there are non non-localised variables.
+ */
+extern struct SN_env * SN_new_env_no_vars(void)
+{
+    return SN_new_env(sizeof(struct SN_env));
+}
+
 extern void SN_delete_env(struct SN_env * z)
 {
     if (z == NULL) return;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`create_s`
- 外部函数：`malloc`
- 大写宏：`NULL`
- 外部类型：`SN_env`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-16825bae39` → 本草稿移入 `cases/defect/auto-postgres-16825bae39/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
