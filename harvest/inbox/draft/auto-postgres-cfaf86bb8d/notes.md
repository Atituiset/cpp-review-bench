# auto-postgres-cfaf86bb8d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13](https://github.com/postgres/postgres/commit/b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13 (https://github.com/postgres/postgres/commit/b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1451；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b89cd7ce5c02e9e1c3f8c3c03e08e19a3db73b13 Fix matching of GROUP BY items that contain no local Vars :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1377,6 +1377,9 @@ substitute_grouped_columns_mutator(Node *node,
 
 	if (node == NULL)
 		return NULL;
+	if (IsA(node, Const) ||
+		IsA(node, Param))
+		return node;			/* constants are always acceptable */
 
 	if (IsA(node, Aggref))
 	{
@@ -1424,12 +1427,48 @@ substitute_grouped_columns_mutator(Node *node,
 			return node;
 	}
 
+	/*
+	 * If this is the targetlist entry of a GROUP BY item that contains no
+	 * Vars of the original query level, replace it with a GROUP Var.
+	 *
+	 * This is the only reference to such an item that we recognize.  The
+	 * item's value does not depend on the input rows, so an equal expression
+	 * elsewhere is not necessarily a reference to it.  For example, it could
+	 * be a constant that the parser generated internally, in a place where a
+	 * Var isn't allowed.
+	 */
+	if (IsA(node, TargetEntry) &&
+		context->have_non_var_grouping &&
+		context->sublevels_up == 0)
+	{
+		TargetEntry *tle = (TargetEntry *) node;
+		int			attnum = 0;
+
+		foreach(gl, context->groupClauses)
+		{
+			TargetEntry *gtle = (TargetEntry *) lfirst(gl);
+
+			attnum++;
+			if (tle->ressortgroupref == gtle->ressortgroupref &&
+				!contain_vars_of_level((Node *) gtle->expr, 0))
+			{
+				tle = flatCopyTargetEntry(tle);
+				tle->expr = (Expr *) buildGroupedVar(attnum,
+													 gtle->ressortgroupref,
+													 context);
+				return (Node *) tle;
+			}
+		}
+	}
+
 	/*
 	 * If we have any GROUP BY items that are not simple Vars, check to see if
 	 * subexpression as a whole matches any GROUP BY item. We need to do this
 	 * at every recursion level so that we recognize GROUPed-BY expressions
 	 * before reaching variables within them.  (Since this approach is pretty
 	 * expensive, we don't do it this way if the items are all simple Vars.)
+	 * As explained above, we ignore items that contain no Vars of the
+	 * original query level.
 	 */
 	if (context->have_non_var_grouping)
 	{
@@ -1448,7 +1487,8 @@ substitute_grouped_columns_mutator(Node *node,
 			TargetEntry *tle = (TargetEntry *) lfirst(gl);
 
 			attnum++;
-			if (equal(node, tle->expr))
+			if (equal(node, tle->expr) &&
+				contain_vars_of_level(node, context->sublevels_up))
 			{
 				/* acceptable, replace it with a GROUP Var */
 				return (Node *) buildGroupedVar(attnum,
@@ -1458,16 +1498,6 @@ substitute_grouped_columns_mutator(Node *node,
 		}
 	}
 
-	/*
-	 * Constants are always acceptable.  We have to do this after we checked
-	 * the subexpression as a whole for a match, because it is possible that
-	 * we have GROUP BY items that are constants, and the constants would
-	 * become not so constant after the grouping step.
-	 */
-	if (IsA(node, Const) ||
-		IsA(node, Param))
-		return node;
-
 	/*
 	 * If we have an ungrouped Var of the original query level, we have a
 	 * failure.  Vars below the original query level are not a problem, and
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bms_add_member`
- 外部函数：`equal`
- 外部函数：`lfirst`
- 外部函数：`list_member_int`
- 外部函数：`makeVar`
- 大写宏：`GROUP`
- 大写宏：`NULL`
- 外部类型：`Aggref`
- 外部类型：`Const`
- 外部类型：`Constants`
- 外部类型：`GROUPed`
- 外部类型：`If`
- 外部类型：`Index`
- 外部类型：`List`
- 外部类型：`Node`
- 外部类型：`Param`
- 外部类型：`ParseNamespaceColumn`
- 外部类型：`ParseNamespaceItem`
- 外部类型：`ParseState`
- 外部类型：`Query`
- 外部类型：`Since`
- 外部类型：`TargetEntry`
- 外部类型：`Var`
- 外部类型：`Vars`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-cfaf86bb8d` → 本草稿移入 `cases/defect/auto-postgres-cfaf86bb8d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
