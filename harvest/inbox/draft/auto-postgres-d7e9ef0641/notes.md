# auto-postgres-d7e9ef0641

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#dd4b3eb20346bcffb7d44a3a935b6e6e252663b6](https://github.com/postgres/postgres/commit/dd4b3eb20346bcffb7d44a3a935b6e6e252663b6) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #dd4b3eb20346bcffb7d44a3a935b6e6e252663b6 (https://github.com/postgres/postgres/commit/dd4b3eb20346bcffb7d44a3a935b6e6e252663b6)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 336；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT dd4b3eb20346bcffb7d44a3a935b6e6e252663b6 Fix virtual generated column evaluation in MERGE RETURNING. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -328,18 +328,32 @@ transform_MERGE_to_join(Query *parse)
 	 * Find all relations nullable by the join.  If that includes the source
 	 * relation, and it is itself a join, we must include all relations under
 	 * it, since there may be Vars above the new join referring to relations
-	 * under the source join.  That cannot happen for the target relation,
-	 * even if it's an expanded view subquery.
+	 * under the source join.  If the target relation is a trigger-updatable
+	 * view, we pull data from the expanded view subquery (identified by
+	 * parse->mergeTargetRelation), so it must be included if it's on the
+	 * nullable side of the join (but we don't need to include relations under
+	 * it, since the query cannot reference them directly).  If
+	 * parse->mergeTargetRelation == parse->resultRelation, we have a regular
+	 * target table, whose attributes are not read from the join.
+	 *
+	 * Note: for a trigger-updatable view, this causes Vars in MERGE actions
+	 * to be marked, but not target Vars in the RETURNING list --- see
+	 * ApplyRetrieveRule(), which points the latter at parse->resultRelation
+	 * (the unmodified copy of the target RTE, whose values are supplied by
+	 * ModifyTable, not read from the join), while leaving the former to refer
+	 * to the expanded view subquery (parse->mergeTargetRelation).
 	 */
 	if (jointype == JOIN_LEFT)
 		nullable_relids = get_relids_in_jointree(source, true, true);
-	else if (jointype == JOIN_RIGHT)
+	else if (jointype == JOIN_RIGHT &&
+			 parse->mergeTargetRelation != parse->resultRelation)
 		nullable_relids = bms_make_singleton(parse->mergeTargetRelation);
 	else if (jointype == JOIN_FULL)
 	{
 		nullable_relids = get_relids_in_jointree(source, true, true);
-		nullable_relids = bms_add_member(nullable_relids,
-										 parse->mergeTargetRelation);
+		if (parse->mergeTargetRelation != parse->resultRelation)
+			nullable_relids = bms_add_member(nullable_relids,
+											 parse->mergeTargetRelation);
 	}
 	else
 		nullable_relids = NULL;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bms_add_member`
- 外部函数：`bms_join`
- 外部函数：`bms_make_singleton`
- 外部函数：`elog`
- 外部函数：`lfirst`
- 外部函数：`nodeTag`
- 大写宏：`ERROR`
- 大写宏：`JOIN_FULL`
- 大写宏：`JOIN_INNER`
- 大写宏：`JOIN_LEFT`
- 大写宏：`JOIN_RIGHT`
- 大写宏：`NULL`
- 外部类型：`Find`
- 外部类型：`FromExpr`
- 外部类型：`If`
- 外部类型：`JoinExpr`
- 外部类型：`ListCell`
- 外部类型：`Node`
- 外部类型：`RangeTblRef`
- 外部类型：`Relids`
- 外部类型：`That`
- 外部类型：`Vars`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-d7e9ef0641` → 本草稿移入 `cases/defect/auto-postgres-d7e9ef0641/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
