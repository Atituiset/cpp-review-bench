# auto-postgres-23e7718485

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
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 19（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 (https://github.com/postgres/postgres/commit/6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 234；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 Fix ts_rewrite() to process successive substitutions accurately. :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -229,20 +229,33 @@ extern int32 tsCompareString(char *a, int lena, char *b, int lenb, bool prefix);
 extern QueryItem *clean_NOT(QueryItem *ptr, int32 *len);
 extern TSQuery cleanup_tsquery_stopwords(TSQuery in, bool noisy);
 
+/*
+ * QTNode: a TSQuery represented in actual tree form.
+ *
+ * Individual QTNodes correspond one-to-one with QueryItems, but instead of
+ * conventions about array positions, the operator tree structure is
+ * represented explicitly by child pointers.  We also carry some flags and
+ * a "sign" field that is the OR of bitmasks representing operand CRCs.
+ *
+ * The QTNodes and their child[] arrays are palloc'd and belong to the
+ * QTNode tree, but the underlying QueryItems may belong to an input
+ * TSQuery, which should not be modified.  The flags indicate whether
+ * or not to free the pointed-to objects when freeing the QTNode tree.
+ */
 typedef struct QTNode
 {
-	QueryItem  *valnode;
-	uint32		flags;
-	int32		nchild;
-	char	   *word;
-	uint32		sign;
-	struct QTNode **child;
+	QueryItem  *valnode;		/* corresponding QueryItem */
+	uint32		flags;			/* see below */
+	int32		nchild;			/* number of child nodes, if an operator */
+	char	   *word;			/* lexeme string, if an operand; or NULL */
+	uint32		sign;			/* CRC bitmask, or union of child signs */
+	struct QTNode **child;		/* array of child nodes, if an operator */
 } QTNode;
 
 /* bits in QTNode.flags */
-#define QTN_NEEDFREE	0x01
-#define QTN_NOCHANGE	0x02
-#define QTN_WORDFREE	0x04
+#define QTN_NEEDFREE	0x01	/* should "valnode" be pfree'd? */
+#define QTN_NOCHANGE	0x02	/* node is already processed by rewrite? */
+#define QTN_WORDFREE	0x04	/* should "word" be pfree'd? */
 
 typedef uint64 TSQuerySign;
 
@@ -263,7 +276,7 @@ DatumGetTSQuerySign(Datum X)
 #define PG_RETURN_TSQUERYSIGN(X)	return TSQuerySignGetDatum(X)
 #define PG_GETARG_TSQUERYSIGN(n)	DatumGetTSQuerySign(PG_GETARG_DATUM(n))
 
-
+/* in tsquery_util.c: */
 extern QTNode *QT2QTN(QueryItem *in, char *operand);
 extern TSQuery QTN2QT(QTNode *in);
 extern void QTNFree(QTNode *in);
@@ -274,7 +287,12 @@ extern int	QTNodeCompare(QTNode *an, QTNode *bn);
 extern QTNode *QTNCopy(QTNode *in);
 extern void QTNClearFlags(QTNode *in, uint32 flags);
 extern bool QTNEq(QTNode *a, QTNode *b);
+extern char *QTNDump(const QTNode *in);
+
+/* in tsquery_op.c: */
 extern TSQuerySign makeTSQuerySign(TSQuery a);
+
+/* in tsquery_rewrite.c: */
 extern QTNode *findsubquery(QTNode *root, QTNode *ex, QTNode *subs,
 							bool *isfind);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`clean_NOT`
- 外部函数：`cleanup_tsquery_stopwords`
- 外部函数：`findsubquery`
- 外部函数：`makeTSQuerySign`
- 大写宏：`PG_GETARG_DATUM`
- 大写宏：`QT2QTN`
- 大写宏：`QTN2QT`
- 外部类型：`Datum`
- 外部类型：`QTNode`
- 外部类型：`QueryItem`
- 外部类型：`TSQuery`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-23e7718485` → 本草稿移入 `cases/defect/auto-postgres-23e7718485/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
