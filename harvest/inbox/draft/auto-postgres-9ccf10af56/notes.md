# auto-postgres-9ccf10af56

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#9774003d95385e129e5f2b31c28d7bfe96a76b16](https://github.com/postgres/postgres/commit/9774003d95385e129e5f2b31c28d7bfe96a76b16) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 22 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9774003d95385e129e5f2b31c28d7bfe96a76b16 (https://github.com/postgres/postgres/commit/9774003d95385e129e5f2b31c28d7bfe96a76b16)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 3863；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9774003d95385e129e5f2b31c28d7bfe96a76b16 Simplify the uniqueness proof for self-join elimination :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -872,7 +872,7 @@ typedef struct PartitionSchemeData *PartitionScheme;
  * populate these fields, for base rels; but someday they might be used for
  * join rels too:
  *
- *		unique_for_rels - list of UniqueRelInfo, each one being a set of other
+ *		unique_for_rels - list of Relid sets, each one being a set of other
  *					rels for which this one has been proven unique
  *		non_unique_for_rels - list of Relid sets, each one being a set of
  *					other rels for which we have tried and failed to prove
@@ -1123,7 +1123,7 @@ typedef struct RelOptInfo
 	/*
 	 * cache space for remembering if we have proven this relation unique
 	 */
-	/* known unique for these other relid set(s) given in UniqueRelInfo(s) */
+	/* known unique for these other relid set(s) */
 	List	   *unique_for_rels;
 	/* known not unique for these set(s) */
 	List	   *non_unique_for_rels;
@@ -3856,35 +3856,4 @@ typedef struct AggTransInfo
 	bool		initValueIsNull;
 } AggTransInfo;
 
-/*
- * UniqueRelInfo caches a fact that a relation is unique when being joined
- * to other relation(s).
- */
-typedef struct UniqueRelInfo
-{
-	pg_node_attr(no_copy_equal, no_read, no_query_jumble)
-
-	NodeTag		type;
-
-	/*
-	 * The relation in consideration is unique when being joined with this set
-	 * of other relation(s).
-	 */
-	Relids		outerrelids;
-
-	/*
-	 * The relation in consideration is unique when considering only clauses
-	 * suitable for self-join (passed split_selfjoin_quals()).
-	 */
-	bool		self_join;
-
-	/*
-	 * Additional clauses from a baserestrictinfo list that were used to prove
-	 * the uniqueness.   We cache it for the self-join checking procedure: a
-	 * self-join can be removed if the outer relation contains strictly the
-	 * same set of clauses.
-	 */
-	List	   *extra_clauses;
-} UniqueRelInfo;
-
 #endif							/* PATHNODES_H */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`join`
- 外部函数：`pg_node_attr`
- 外部函数：`relation`
- 外部函数：`set`
- 外部函数：`split_selfjoin_quals`
- 大写宏：`PATHNODES_H`
- 外部类型：`Additional`
- 外部类型：`AggTransInfo`
- 外部类型：`Bitmapset`
- 外部类型：`Datum`
- 外部类型：`Expr`
- 外部类型：`Initial`
- 外部类型：`Inputs`
- 外部类型：`InvalidOid`
- 外部类型：`List`
- 外部类型：`NodeTag`
- 外部类型：`Oid`
- 外部类型：`Relid`
- 外部类型：`Space`
- 外部类型：`The`
- 外部类型：`UniqueRelInfo`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9ccf10af56` → 本草稿移入 `cases/defect/auto-postgres-9ccf10af56/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
