# auto-sqlite-526db40888

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8ddcf3bba14763536fdfc12e69fab4367f53e66a](https://github.com/sqlite/sqlite/commit/8ddcf3bba14763536fdfc12e69fab4367f53e66a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8ddcf3bba14763536fdfc12e69fab4367f53e66a (https://github.com/sqlite/sqlite/commit/8ddcf3bba14763536fdfc12e69fab4367f53e66a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 850；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8ddcf3bba14763536fdfc12e69fab4367f53e66a Fix unreachable branches added by [fdb39f149d84ae42]. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -847,7 +847,8 @@ static int selectWindowRewriteExprCb(Walker *pWalker, Expr *pExpr){
       iCol = windowSubColumn(pParse, p, pExpr, 0);
       if( bSubtype ) iSubCol = windowSubColumn(pParse, p, pExpr, 1);
       if( db->mallocFailed ) return WRC_Abort;
-      if( p->pSub ){
+      /*     v----- ALWAYS() due to the mallocFailed check on previous line */
+      if( ALWAYS(p->pSub) ){
         int f = pExpr->flags & (EP_Collate|EP_OuterON|EP_InnerON);
         int iJoin = pExpr->w.iJoin;
 
@@ -875,11 +876,11 @@ static int selectWindowRewriteExprCb(Walker *pWalker, Expr *pExpr){
           memcpy(pExpr, pNew, sizeof(Expr));
           sqlite3DbFree(db, pNew);
           pExpr->flags |= f;
-          if( (f & (EP_OuterON|EP_InnerON)) ) pExpr->w.iJoin = iJoin;
+          assert( (f & (EP_OuterON|EP_InnerON))==0 );
           return WRC_Prune;
         }
       }
-      if( pParse->db->mallocFailed ) return WRC_Abort;
+      assert( db->mallocFailed==0 ); /* Due to prior mallocFailed check above */
       break;
     }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memcpy`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3ExprCompare`
- 外部函数：`sqlite3ExprDup`
- 外部函数：`sqlite3ExprListAppend`
- 外部函数：`sqlite3PExpr`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_FUNCTION`
- 大写宏：`TK_SUBTYPE`
- 外部类型：`EP_Collate`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_OuterON`
- 外部类型：`Expr`
- 外部类型：`Parse`
- 外部类型：`WRC_Abort`
- 外部类型：`WRC_Prune`
- 外部类型：`WindowRewrite`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-526db40888` → 本草稿移入 `cases/defect/auto-sqlite-526db40888/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
