# auto-postgres-e944a40c54

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#a06f5636f627f58e7c41410b530a845017b3a59a](https://github.com/postgres/postgres/commit/a06f5636f627f58e7c41410b530a845017b3a59a) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 228 |
| 编译错误数（gcc syntax-only） | 51（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a06f5636f627f58e7c41410b530a845017b3a59a (https://github.com/postgres/postgres/commit/a06f5636f627f58e7c41410b530a845017b3a59a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a06f5636f627f58e7c41410b530a845017b3a59a Add IMPLIES logical operator. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3749,6 +3749,16 @@ deparseBoolExpr(BoolExpr *node, deparse_expr_cxt *context)
 			deparseExpr(linitial(node->args), context);
 			appendStringInfoChar(buf, ')');
 			return;
+		case IMPLIES_EXPR:
+
+			/*
+			 * The planner replaces IMPLIES with the equivalent NOT and OR
+			 * during expression preprocessing, so we should never see an
+			 * IMPLIES_EXPR here.
+			 */
+		default:
+			elog(ERROR, "unrecognized boolop: %d", (int) node->boolop);
+			break;
 	}
 
 	appendStringInfoChar(buf, '(');
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendStringInfoChar`
- 外部函数：`appendStringInfoString`
- 外部函数：`bms_is_member`
- 外部函数：`deparse_type_name`
- 外部函数：`elog`
- 外部函数：`format_type_extended`
- 外部函数：`is_builtin`
- 外部函数：`lappend_int`
- 外部函数：`list_length`
- 大写宏：`CASE`
- 大写宏：`CTID`
- 大写宏：`END`
- 大写宏：`ERROR`
- 大写宏：`FORMAT_TYPE_FORCE_QUALIFY`
- 大写宏：`FORMAT_TYPE_TYPEMOD_GIVEN`
- 大写宏：`FROM`
- 大写宏：`INNER`
- 大写宏：`NIL`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`OID`
- 大写宏：`RETURNING`
- 大写宏：`ROW`
- 大写宏：`ROWS`
- 大写宏：`RTE`
- 大写宏：`RTE_FUNCTION`
- 大写宏：`THEN`
- 大写宏：`WHEN`
- 外部类型：`Add`
- 外部类型：`All`
- 外部类型：`Bitmapset`
- 外部类型：`Both`
- 外部类型：`Don`
- 外部类型：`FirstLowInvalidHeapAttributeNumber`
- 外部类型：`Function`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`Ignore`
- 外部类型：`Index`
- 外部类型：`List`
- 外部类型：`NULLs`
- 外部类型：`Oid`
- 外部类型：`Only`
- 外部类型：`Params`
- 外部类型：`PlannerInfo`
- 外部类型：`RTEs`
- 外部类型：`RangeTblEntry`
- 外部类型：`RelOptInfo`
- 外部类型：`Relation`
- 外部类型：`Same`
- 外部类型：`SelfItemPointerAttributeNumber`
- 外部类型：`StringInfo`
- 外部类型：`System`
- 外部类型：`TableOidAttributeNumber`
- 外部类型：`The`
- 外部类型：`TupleDesc`
- 外部类型：`Var`
- 外部类型：`We`
- 外部类型：`Without`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-e944a40c54` → 本草稿移入 `cases/defect/auto-postgres-e944a40c54/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
