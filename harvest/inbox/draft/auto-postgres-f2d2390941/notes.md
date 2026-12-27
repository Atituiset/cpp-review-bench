# auto-postgres-f2d2390941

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
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 (https://github.com/postgres/postgres/commit/6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6eaeecdaa7fe484f2a85b7f2eaf240b3e4b19cd1 Fix ts_rewrite() to process successive substitutions accurately. :: PR 修复动作推断：修复前越界访问（加边界/长度检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -18,6 +18,10 @@
 #include "tsearch/ts_utils.h"
 #include "varatt.h"
 
+#ifdef TSQUERY_DEBUG
+static void QTNDumpRecurse(const QTNode *in, int level, StringInfo buf);
+#endif
+
 /*
  * Build QTNode tree for a tsquery given in QueryItem array format.
  */
@@ -158,6 +162,9 @@ cmpQTN(const void *a, const void *b)
 /*
  * Canonicalize a QTNode tree by sorting the children of AND/OR nodes
  * into an arbitrary but well-defined order.
+ *
+ * We needn't recompute the "sign" fields since the set of operand nodes
+ * below any given operator node doesn't change.
  */
 void
 QTNSort(QTNode *in)
@@ -196,6 +203,13 @@ QTNEq(QTNode *a, QTNode *b)
  *	OR			OR
  * a  OR	-> a b c
  *	 b	c
+ *
+ * We needn't recompute the "sign" fields since the set of operand nodes
+ * below any surviving operator node doesn't change.
+ *
+ * Note non-obvious property: this allocates no entirely-new storage, so
+ * the tree remains within its original memory context, even if that is
+ * not CurrentMemoryContext.
  */
 void
 QTNTernary(QTNode *in)
@@ -280,6 +294,7 @@ QTNBinary(QTNode *in)
 		in->child[0] = nn;
 		in->child[1] = in->child[in->nchild - 1];
 		in->nchild--;
+		/* "in"'s sign value doesn't change */
 	}
 }
 
@@ -436,6 +451,11 @@ QTNCopy(QTNode *in)
 
 /*
  * Clear the specified flag bit(s) in all nodes of a QTNode tree.
+ *
+ * This also recomputes the "sign" fields of non-leaf nodes.  We could
+ * expose that as a separate primitive, but it'd require a separate pass
+ * over the tree which seems inefficient.  Pass flags = 0 if you just
+ * want sign recalculation.
  */
 void
 QTNClearFlags(QTNode *in, uint32 flags)
@@ -447,9 +467,85 @@ QTNClearFlags(QTNode *in, uint32 flags)
 
 	if (in->valnode->type != QI_VAL)
 	{
+		uint32		newsign = 0;
 		int			i;
 
 		for (i = 0; i < in->nchild; i++)
+		{
 			QTNClearFlags(in->child[i], flags);
+			newsign |= in->child[i]->sign;
+		}
+		in->sign = newsign;
+	}
+}
+
+#ifdef TSQUERY_DEBUG			/* optional debugging support */
+
+/*
+ * Dump a QTNode tree.
+ *
+ * Returns a palloc'd string representing the tree's contents, for debugging.
+ */
+char *
+QTNDump(const QTNode *in)
+{
+	StringInfoData buf;
+
+	initStringInfo(&buf);
+	if (in)
+		QTNDumpRecurse(in, 0, &buf);
+	return buf.data;
+}
+
+static void
+QTNDumpRecurse(const QTNode *in, int level, StringInfo buf)
+{
+	/* since this function recurses, it could be driven to stack overflow. */
+	check_stack_depth();
+
+	for (int i = 0; i < level; i++)
+		appendStringInfoString(buf, "  ");
+
+	if (in->valnode->type == QI_OPR)
+	{
+		QueryOperator *op = &in->valnode->qoperator;
+
+		switch (op->oper)
+		{
+			case OP_NOT:
+				appendStringInfoString(buf, "NOT");
+				break;
+			case OP_AND:
+				appendStringInfoString(buf, "AND");
+				break;
+			case OP_OR:
+				appendStringInfoString(buf, "OR");
+				break;
+			case OP_PHRASE:
+				appendStringInfo(buf, "PHRASE dist %d", op->distance);
+				break;
+			default:
+				appendStringInfo(buf, "??? = %d", op->oper);
+				break;
+		}
+
+		appendStringInfo(buf, " flags 0x%x sign 0x%x\n", in->flags, in->sign);
+		for (int i = 0; i < in->nchild; i++)
+			QTNDumpRecurse(in->child[i], level + 1, buf);
 	}
+	else if (in->valnode->type == QI_VAL)
+	{
+		QueryOperand *opnd = &in->valnode->qoperand;
+
+		appendStringInfo(buf, "VAL '%s' CRC 0x%x", in->word, opnd->valcrc);
+		if (opnd->length != strlen(in->word))
+			appendStringInfo(buf, " (bad length %d)", opnd->length);
+		appendStringInfo(buf, " weight 0x%x prefix %d",
+						 opnd->weight, (int) opnd->prefix);
+		appendStringInfo(buf, " flags 0x%x sign 0x%x\n", in->flags, in->sign);
+	}
+	else
+		elog(ERROR, "unrecognized QueryItem type: %d", in->valnode->type);
 }
+
+#endif							/* TSQUERY_DEBUG */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`check_stack_depth`
- 外部函数：`elog`
- 外部函数：`memcpy`
- 外部函数：`memmove`
- 外部函数：`pfree`
- 外部函数：`qsort`
- 外部函数：`repalloc_array`
- 外部函数：`tsCompareString`
- 大写宏：`AND`
- 大写宏：`ERROR`
- 大写宏：`OP_AND`
- 大写宏：`OP_OR`
- 大写宏：`OP_PHRASE`
- 大写宏：`QI_OPR`
- 大写宏：`QI_VAL`
- 大写宏：`QTN_NEEDFREE`
- 外部类型：`Build`
- 外部类型：`Canonicalize`
- 外部类型：`Clear`
- 外部类型：`Only`
- 外部类型：`QTNode`
- 外部类型：`QueryItem`
- 外部类型：`QueryOperand`
- 外部类型：`QueryOperator`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-f2d2390941` → 本草稿移入 `cases/defect/auto-postgres-f2d2390941/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
