# auto-postgres-28b2d171b4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#76a61ad420534dbf09aa19d0807b09bf6434925e](https://github.com/postgres/postgres/commit/76a61ad420534dbf09aa19d0807b09bf6434925e) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #76a61ad420534dbf09aa19d0807b09bf6434925e (https://github.com/postgres/postgres/commit/76a61ad420534dbf09aa19d0807b09bf6434925e)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 15（原始 PR diff 行 3481；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 76a61ad420534dbf09aa19d0807b09bf6434925e Put the scanned relation's CTID first in parameterized TID quals :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3457,8 +3457,8 @@ create_tidscan_plan(PlannerInfo *root, TidPath *best_path,
 	 * still in RestrictInfo form, and drop any that are redundant with the
 	 * tidqual.
 	 *
-	 * In normal cases simple pointer equality checks will be enough to spot
-	 * duplicate RestrictInfos, so we try that first.
+	 * In normal cases matching rinfo_serial will be enough to spot duplicate
+	 * RestrictInfos, including commuted copies, so we try that first.
 	 *
 	 * Another common case is that a scan_clauses entry is generated from the
 	 * same EquivalenceClass as some tidqual, and is therefore redundant with
@@ -3469,6 +3469,7 @@ create_tidscan_plan(PlannerInfo *root, TidPath *best_path,
 	 */
 	if (list_length(tidquals) == 1)
 	{
+		RestrictInfo *tidqual = linitial_node(RestrictInfo, tidquals);
 		List	   *qpqual = NIL;
 		ListCell   *l;
 
@@ -3478,7 +3479,7 @@ create_tidscan_plan(PlannerInfo *root, TidPath *best_path,
 
 			if (rinfo->pseudoconstant)
 				continue;		/* we may drop pseudoconstants here */
-			if (list_member_ptr(tidquals, rinfo))
+			if (rinfo->rinfo_serial == tidqual->rinfo_serial)
 				continue;		/* simple duplicate */
 			if (is_redundant_derived_clause(rinfo, tidquals))
 				continue;		/* derived from same EquivalenceClass */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`is_redundant_derived_clause`
- 外部函数：`list_length`
- 外部函数：`list_member_ptr`
- 大写宏：`NIL`
- 外部类型：`Another`
- 外部类型：`EquivalenceClass`
- 外部类型：`In`
- 外部类型：`List`
- 外部类型：`ListCell`
- 外部类型：`RestrictInfo`
- 外部类型：`RestrictInfos`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-28b2d171b4` → 本草稿移入 `cases/defect/auto-postgres-28b2d171b4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
