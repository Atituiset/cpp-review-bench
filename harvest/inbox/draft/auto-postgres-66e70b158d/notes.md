# auto-postgres-66e70b158d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#88771ce3c6a7af5d93c2d7865e4738c24689be4a](https://github.com/postgres/postgres/commit/88771ce3c6a7af5d93c2d7865e4738c24689be4a) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #88771ce3c6a7af5d93c2d7865e4738c24689be4a (https://github.com/postgres/postgres/commit/88771ce3c6a7af5d93c2d7865e4738c24689be4a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 1916；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 88771ce3c6a7af5d93c2d7865e4738c24689be4a Fix MCV extended statistics with boolean clauses on domains over bool :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1621,6 +1621,13 @@ mcv_get_match_bitmap(PlannerInfo *root, List *clauses,
 		if (IsA(clause, RestrictInfo))
 			clause = (Node *) ((RestrictInfo *) clause)->clause;
 
+		/*
+		 * Look inside any binary-compatible relabeling, as
+		 * statext_is_compatible_clause_internal() does.
+		 */
+		if (IsA(clause, RelabelType))
+			clause = (Node *) ((RelabelType *) clause)->arg;
+
 		/*
 		 * Handle the various types of clauses - OpClause, NullTest and
 		 * AND/OR/NOT
@@ -1913,7 +1920,7 @@ mcv_get_match_bitmap(PlannerInfo *root, List *clauses,
 			/* match the attribute to a dimension of the statistic */
 			int			idx = bms_member_index(keys, var->varattno);
 
-			Assert(var->vartype == BOOLOID);
+			Assert(getBaseType(var->vartype) == BOOLOID);
 
 			/*
 			 * Walk through the MCV items and evaluate the current clause. We
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bms_member_index`
- 大写宏：`AND`
- 大写宏：`BOOLOID`
- 大写宏：`MCV`
- 大写宏：`NOT`
- 外部类型：`Handle`
- 外部类型：`Node`
- 外部类型：`NullTest`
- 外部类型：`OpClause`
- 外部类型：`RestrictInfo`
- 外部类型：`Walk`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-66e70b158d` → 本草稿移入 `cases/defect/auto-postgres-66e70b158d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
