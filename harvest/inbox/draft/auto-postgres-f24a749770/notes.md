# auto-postgres-f24a749770

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#7d3351719bd21401d9bc5a7d521e2ca78c039bb1](https://github.com/postgres/postgres/commit/7d3351719bd21401d9bc5a7d521e2ca78c039bb1) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 13 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7d3351719bd21401d9bc5a7d521e2ca78c039bb1 (https://github.com/postgres/postgres/commit/7d3351719bd21401d9bc5a7d521e2ca78c039bb1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 188；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7d3351719bd21401d9bc5a7d521e2ca78c039bb1 Fix macro substitution in sort_template.h :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -59,7 +59,7 @@
  *
  *	  ST_SORT_compare_function is a function pointer of the following type:
  *
- *	  int (*)(const ST_ELEMENT_TYPE *a, const ST_ELEMENT_TYPE *b,
+ *	  int (*)(ST_ELEMENT_TYPE const *a, ST_ELEMENT_TYPE const *b,
  *			  [ST_COMPARE_ARG_TYPE *arg])
  *
  * HISTORY
@@ -185,8 +185,8 @@
 #ifdef ST_DECLARE
 
 #ifdef ST_COMPARE_RUNTIME_POINTER
-typedef int (*ST_COMPARATOR_TYPE_NAME) (const ST_ELEMENT_TYPE *,
-										const ST_ELEMENT_TYPE * ST_SORT_PROTO_ARG);
+typedef int (*ST_COMPARATOR_TYPE_NAME) (ST_ELEMENT_TYPE const *,
+										ST_ELEMENT_TYPE const *ST_SORT_PROTO_ARG);
 #endif
 
 /* Declare the sort function.  Note optional arguments at end. */
@@ -296,14 +296,14 @@ ST_SORT(ST_ELEMENT_TYPE * data, size_t n
 		ST_SORT_PROTO_COMPARE
 		ST_SORT_PROTO_ARG)
 {
-	ST_POINTER_TYPE *a = (ST_POINTER_TYPE *) data,
-			   *pa,
-			   *pb,
-			   *pc,
-			   *pd,
-			   *pl,
-			   *pm,
-			   *pn;
+	ST_POINTER_TYPE *a = (ST_POINTER_TYPE *) data;
+	ST_POINTER_TYPE *pa;
+	ST_POINTER_TYPE *pb;
+	ST_POINTER_TYPE *pc;
+	ST_POINTER_TYPE *pd;
+	ST_POINTER_TYPE *pl;
+	ST_POINTER_TYPE *pm;
+	ST_POINTER_TYPE *pn;
 	size_t		d1,
 				d2;
 	int			r,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`int`
- 大写宏：`CHECK_FOR_INTERRUPTS`
- 大写宏：`HISTORY`
- 大写宏：`NULL`
- 大写宏：`ST_COMPARE_ARG_TYPE`
- 大写宏：`ST_COMPARE_RUNTIME_POINTER`
- 大写宏：`ST_DECLARE`
- 大写宏：`ST_SCOPE`
- 大写宏：`ST_SORT`
- 外部类型：`Declare`
- 外部类型：`Iterate`
- 外部类型：`Not`
- 外部类型：`Note`
- 外部类型：`Recurse`
- 外部类型：`ST_SORT_compare_function`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-f24a749770` → 本草稿移入 `cases/defect/auto-postgres-f24a749770/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
