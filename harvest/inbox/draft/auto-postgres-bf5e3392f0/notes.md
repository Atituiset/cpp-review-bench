# auto-postgres-bf5e3392f0

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1](https://github.com/postgres/postgres/commit/6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-27 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 (https://github.com/postgres/postgres/commit/6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 163；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 Fix ts_rewrite() to process successive substitutions accurately. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -157,10 +157,23 @@ TSVectorGetDatum(const TSVectorData *X)
 /*
  * TSQuery
  *
+ * TSQuery contains a linear array of QueryItem structs; each QueryItem is
+ * a QueryOperator or QueryOperand.  The tree structure of the query is
+ * represented indirectly: the first array entry is the top-level operator,
+ * its right or only child is the following array entry, and if it's a binary
+ * operator then its left child is "item->left" positions after it.  The same
+ * holds recursively for child operators.  The bottom level of the tree is
+ * QueryOperands representing individual lexeme matches.
  *
+ * See also the QTNode structure defined in ts_utils.h, which is an actual
+ * tree structure built atop a QueryItem array.  We use that representation
+ * for various in-memory manipulations.
+ *
+ * Note: TSQuery is 4-bytes aligned, so make sure there's no fields
+ * inside QueryItem requiring 8-byte alignment, like int64.
  */
 
-typedef int8 QueryItemType;
+typedef int8 QueryItemType;		/* Is this a QueryOperand or QueryOperator? */
 
 /* Valid values for QueryItemType: */
 #define QI_VAL 1
@@ -170,20 +183,22 @@ typedef int8 QueryItemType;
 								 * legal type elsewhere. */
 
 /*
- * QueryItem is one node in tsquery - operator or operand.
+ * QueryOperand: a single tsquery item representing a lexeme match,
+ * which can be an exact or prefix match, and can be restricted to
+ * specific lexeme weight(s).
  */
 typedef struct
 {
-	QueryItemType type;			/* operand or kind of operator (ts_tokentype) */
-	uint8		weight;			/* weights of operand to search. It's a
-								 * bitmask of allowed weights. if it =0 then
-								 * any weight are allowed. Weights and bit
-								 * map: A: 1<<3 B: 1<<2 C: 1<<1 D: 1<<0 */
+	QueryItemType type;			/* QI_VAL for a QueryOperand */
+	uint8		weight;			/* weights of operands to match. It's a
+								 * bitmask of allowed weights. If it's 0 then
+								 * any weight is allowed. Weights and bit map:
+								 * A: 1<<3 B: 1<<2 C: 1<<1 D: 1<<0 */
 	bool		prefix;			/* true if it's a prefix search */
-	int32		valcrc;			/* XXX: pg_crc32 would be a more appropriate
-								 * data type, but we use comparisons to signed
-								 * integers in the code. They would need to be
-								 * changed as well. */
+	int32		valcrc;			/* CRC of text string.  XXX: pg_crc32 would be
+								 * a more appropriate data type, but we use
+								 * comparisons to signed integers in the code.
+								 * They would need to be changed as well. */
 
 	/* pointer to text value of operand, must correlate with WordEntry */
 	uint32
@@ -208,19 +223,22 @@ extern PGDLLIMPORT const int tsearch_op_priority[OP_COUNT];
 /* get QueryOperator priority */
 #define QO_PRIORITY(x)	OP_PRIORITY(((QueryOperator *) (x))->oper)
 
+/*
+ * QueryOperator: a single combining operator of a tsquery.
+ */
 typedef struct
 {
-	QueryItemType type;
-	int8		oper;			/* see above */
+	QueryItemType type;			/* QI_OPR for a QueryOperator */
+	int8		oper;			/* see allowed values above */
 	int16		distance;		/* distance between args for OP_PHRASE */
 	uint32		left;			/* pointer to left operand. Right operand is
-								 * item + 1, left operand is placed
+								 * item + 1, left operand (if any) is at
 								 * item+item->left */
 } QueryOperator;
 
 /*
- * Note: TSQuery is 4-bytes aligned, so make sure there's no fields
- * inside QueryItem requiring 8-byte alignment, like int64.
+ * QueryItem: a union of QueryOperator and QueryOperand.
+ * For convenience, we also expose the determinant field "type".
  */
 typedef union
 {
@@ -230,8 +248,18 @@ typedef union
 } QueryItem;
 
 /*
- * Storage:
- *	(len)(size)(array of QueryItem)(operands as '\0'-terminated c-strings)
+ * TSQuery type.
+ *
+ * Structure of tsquery datatype:
+ * 1) standard varlena header
+ * 2) int32		size - number of QueryItems
+ * 3) Array of QueryItems
+ * 4) Per-QueryOperand string storage
+ *
+ * As in TSVector, the "distance" fields in QueryOperands give the offset
+ * from the 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`operator`
- 大写宏：`OP_PHRASE`
- 大写宏：`PG_DETOAST_DATUM_COPY`
- 大写宏：`XXX`
- 外部类型：`It`
- 外部类型：`Note`
- 外部类型：`QueryItem`
- 外部类型：`QueryOperand`
- 外部类型：`QueryOperator`
- 外部类型：`Right`
- 外部类型：`Storage`
- 外部类型：`TSQuery`
- 外部类型：`They`
- 外部类型：`Valid`
- 外部类型：`Weights`
- 外部类型：`WordEntry`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-bf5e3392f0` → 本草稿移入 `cases/defect/auto-postgres-bf5e3392f0/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
