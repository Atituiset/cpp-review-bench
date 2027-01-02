# auto-sqlite-1b0af24035

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#49141bf22b350a46cb4e9eb014e4fd64e04924ad](https://github.com/sqlite/sqlite/commit/49141bf22b350a46cb4e9eb014e4fd64e04924ad) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2027-01-02 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 59 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #49141bf22b350a46cb4e9eb014e4fd64e04924ad (https://github.com/sqlite/sqlite/commit/49141bf22b350a46cb4e9eb014e4fd64e04924ad)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 49141bf22b350a46cb4e9eb014e4fd64e04924ad Keep EP_Subquery (and EP_HasFunc) correct when a COLLATE operator is added  :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4104,6 +4104,7 @@ static Expr *substExpr(
           ifNullRow.iTable = pSubst->iNewTable;
           ifNullRow.iColumn = -99;
           ifNullRow.flags = EP_IfNullRow;
+          ifNullRow.flags |= pCopy->flags & (EP_Subquery|EP_HasFunc);
           pCopy = &ifNullRow;
         }
         testcase( ExprHasProperty(pCopy, EP_Subquery) );
@@ -4191,6 +4192,20 @@ static Expr *substExpr(
       substExprList(pSubst, pWin->pOrderBy);
     }
 #endif
+    if( pSubst->pParse->nErr==0 ){
+      /* A substituted column might contain a subquery or a function.
+      ** Record that in this node, as the parser would have. */
+      if( pExpr->pLeft ){
+        pExpr->flags |= pExpr->pLeft->flags & (EP_Subquery|EP_HasFunc);
+      }
+      if( pExpr->pRight ){
+        pExpr->flags |= pExpr->pRight->flags & (EP_Subquery|EP_HasFunc);
+      }
+      if( !ExprUseXSelect(pExpr) && pExpr->x.pList ){
+        pExpr->flags |=
+           sqlite3ExprListFlags(pExpr->x.pList) & (EP_Subquery|EP_HasFunc);
+      }
+    }
   }
   return pExpr;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memset`
- 外部函数：`sqlite3ExprAddCollateString`
- 外部函数：`sqlite3ExprCanReturnSubtype`
- 外部函数：`sqlite3ExprCollSeq`
- 外部函数：`sqlite3ExprDelete`
- 外部函数：`sqlite3ExprDup`
- 外部函数：`sqlite3ExprIsVector`
- 外部函数：`sqlite3ExprTruthValue`
- 外部函数：`sqlite3VectorErrorMsg`
- 外部函数：`substExprList`
- 外部函数：`substSelect`
- 外部函数：`testcase`
- 外部函数：`unwrapIfNullRow`
- 大写宏：`BINARY`
- 大写宏：`FROM`
- 大写宏：`SQLITE_ALLOW_ROWID_IN_VIEW`
- 大写宏：`SQLITE_OMIT_WINDOWFUNC`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_COLLATE`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_IF_NULL_ROW`
- 大写宏：`TK_INTEGER`
- 大写宏：`TK_NULL`
- 大写宏：`TK_TRUEFALSE`
- 外部类型：`Add`
- 外部类型：`CollSeq`
- 外部类型：`Collation`
- 外部类型：`Depth`
- 外部类型：`Description`
- 外部类型：`EP_CanBeNull`
- 外部类型：`EP_Collate`
- 外部类型：`EP_FixedCol`
- 外部类型：`EP_IfNullRow`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_NoReduce`
- 外部类型：`EP_OuterON`
- 外部类型：`EP_Reduced`
- 外部类型：`EP_Subquery`
- 外部类型：`EP_SubtArg`
- 外部类型：`EP_TokenOnly`
- 外部类型：`EP_WinFunc`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`In`
- 外部类型：`New`
- 外部类型：`Parse`
- 外部类型：`Replace`
- 外部类型：`Replacement`
- 外部类型：`See`
- 外部类型：`SubstContext`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Top`
- 外部类型：`Unwrap`
- 外部类型：`Window`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1b0af24035` → 本草稿移入 `cases/defect/auto-sqlite-1b0af24035/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
