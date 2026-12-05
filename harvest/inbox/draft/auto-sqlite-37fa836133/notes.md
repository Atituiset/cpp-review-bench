# auto-sqlite-37fa836133

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#107cbc8b41f546c696e2a30b86faa051f6eda3ef](https://github.com/sqlite/sqlite/commit/107cbc8b41f546c696e2a30b86faa051f6eda3ef) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #107cbc8b41f546c696e2a30b86faa051f6eda3ef (https://github.com/sqlite/sqlite/commit/107cbc8b41f546c696e2a30b86faa051f6eda3ef)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 107cbc8b41f546c696e2a30b86faa051f6eda3ef The USING column of a FULL JOIN has the affinity of the left table, but its :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -169,6 +169,27 @@ int sqlite3ExprDataType(const Expr *pExpr){
   return 0x00;
 }
 
+/*
+** pExpr has TEXT affinity.  Return true if its value might be a number
+** anyway.  This happens for the USING column of a FULL JOIN, which is
+** coalesce(L.x, R.x) with the affinity of L.x, and for a column of a
+** subquery, view, or CTE that returns such a value.
+*/
+int sqlite3ExprTextMayBeNumeric(const Expr *pExpr){
+  if( sqlite3ExprDataType(pExpr) & 0x01 ) return 1;
+  pExpr = sqlite3ExprSkipCollate((Expr*)pExpr);
+  if( pExpr->op==TK_COLUMN ){
+    assert( ExprUseYTab(pExpr) && pExpr->y.pTab!=0 );
+    /* A rowid is numeric, so sqlite3ExprDataType() has already returned. */
+    if( ALWAYS(pExpr->iColumn>=0)
+     && (pExpr->y.pTab->aCol[pExpr->iColumn].colFlags & COLFLAG_NOTTEXT)!=0
+    ){
+      return 1;
+    }
+  }
+  return 0;
+}
+
 /*
 ** Set the collating sequence for expression pExpr to be the collating
 ** sequence named by pToken.   Return a pointer to a new Expr node that
@@ -2971,6 +2992,11 @@ static int exprScanOperand(Walker *pWalker, Expr *pOp){
       m |= GBOP_GROUPBY;
       if( aff<=SQLITE_AFF_NONE ) m |= GBOP_NOAFF;
       if( aff!=SQLITE_AFF_TEXT && pOp->op!=TK_CONCAT ) m |= GBOP_INEXACT;
+      if( aff==SQLITE_AFF_TEXT && sqlite3ExprTextMayBeNumeric(pOp) ){
+        /* TEXT affinity was not applied to the values of this term, so
+        ** treat it as a term with no affinity that might be a number. */
+        m |= GBOP_INEXACT|GBOP_NOAFF;
+      }
     }
     if( aff==SQLITE_AFF_TEXT ) m |= GBOP_TEXT;
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`GROUP`
- 大写宏：`SQLITE_AFF_NONE`
- 大写宏：`SQLITE_AFF_TEXT`
- 大写宏：`TEXT`
- 大写宏：`TK_CONCAT`
- 外部类型：`Expr`
- 外部类型：`Return`
- 外部类型：`Set`
- 外部类型：`That`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-37fa836133` → 本草稿移入 `cases/defect/auto-sqlite-37fa836133/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
