# auto-sqlite-c066396644

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#002622a2fd12e3cb0794a90ffd2624591d81854c](https://github.com/sqlite/sqlite/commit/002622a2fd12e3cb0794a90ffd2624591d81854c) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 22 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #002622a2fd12e3cb0794a90ffd2624591d81854c (https://github.com/sqlite/sqlite/commit/002622a2fd12e3cb0794a90ffd2624591d81854c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 8007；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 002622a2fd12e3cb0794a90ffd2624591d81854c Avoid a case of leaving (and later using) a pointer to a stack variable in a heap data structure when an error occurs wh :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -8004,7 +8004,11 @@ static int analyzeAggregate(Walker *pWalker, Expr *pExpr){
       tmp.iTable = pIEpr->iIdxCur;
       tmp.iColumn = pIEpr->iIdxCol;
       findOrCreateAggInfoColumn(pParse, pAggInfo, &tmp);
-      if( pParse->nErr ){ return WRC_Abort; }
+      if( pParse->nErr ){ 
+        assert( tmp.pAggInfo==0 || pAggInfo->aCol[tmp.iAgg].pCExpr==&tmp );
+        if( tmp.pAggInfo ) pAggInfo->aCol[tmp.iAgg].pCExpr = 0;
+        return WRC_Abort; 
+      }
       assert( pAggInfo->aCol!=0 );
       assert( tmp.iAgg<pAggInfo->nColumn );
       pAggInfo->aCol[tmp.iAgg].pCExpr = pExpr;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3ArrayAllocate`
- 外部函数：`sqlite3ErrorMsg`
- 大写宏：`OOM`
- 大写宏：`SMXV`
- 大写宏：`SQLITE_LIMIT_COLUMN`
- 大写宏：`TK_AGG_COLUMN`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_IF_NULL_ROW`
- 大写宏：`VIRTUAL`
- 外部类型：`AggInfo`
- 外部类型：`AggInfo_col`
- 外部类型：`EP_NoReduce`
- 外部类型：`EP_SubtArg`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`ExprList_item`
- 外部类型：`If`
- 外部类型：`Parse`
- 外部类型：`Parsing`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`WRC_Abort`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-c066396644` → 本草稿移入 `cases/defect/auto-sqlite-c066396644/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
