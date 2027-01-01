# auto-sqlite-8170fd081f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f2cdb6df7cdd899dab950a10bb07932e16f5b498](https://github.com/sqlite/sqlite/commit/f2cdb6df7cdd899dab950a10bb07932e16f5b498) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f2cdb6df7cdd899dab950a10bb07932e16f5b498 (https://github.com/sqlite/sqlite/commit/f2cdb6df7cdd899dab950a10bb07932e16f5b498)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 11（原始 PR diff 行 4285；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f2cdb6df7cdd899dab950a10bb07932e16f5b498 Extend the fix of [496bbff910] so that a scalar subquery that is a compound  :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4219,6 +4219,7 @@ int sqlite3CodeSubselect(Parse *pParse, Expr *pExpr){
   SelectDest dest;            /* How to deal with SELECT result */
   int nReg;                   /* Registers to allocate */
   Expr *pLimit;               /* New limit expression */
+  Select *pX;                 /* For searching the compound for DISTINCT */
 #ifdef SQLITE_ENABLE_STMT_SCANSTATUS
   int addrExplain;            /* Address of OP_Explain instruction */
 #endif
@@ -4282,7 +4283,12 @@ int sqlite3CodeSubselect(Parse *pParse, Expr *pExpr){
   pParse->nMem += nReg;
   if( pExpr->op==TK_SELECT ){
     dest.eDest = SRT_Mem;
-    if( (pSel->selFlags&SF_Distinct) && pSel->pLimit && pSel->pLimit->pRight ){
+    pX = 0;
+    if( pSel->pLimit && pSel->pLimit->pRight ){
+      /* Look for DISTINCT on any arm of a compound SELECT */
+      for(pX=pSel; pX && (pX->selFlags&SF_Distinct)==0; pX=pX->pPrior){}
+    }
+    if( pX ){
       /* If there is both a DISTINCT and an OFFSET clause, then allocate
       ** a separate dest.iSdst array for sqlite3Select() and other
       ** routines to populate. In this case results will be copied over
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3Select`
- 大写宏：`DISTINCT`
- 大写宏：`OFFSET`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_ENABLE_STMT_SCANSTATUS`
- 大写宏：`TK_SELECT`
- 外部类型：`Address`
- 外部类型：`Expr`
- 外部类型：`How`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`New`
- 外部类型：`OP_Explain`
- 外部类型：`Registers`
- 外部类型：`SF_Distinct`
- 外部类型：`SRT_Mem`
- 外部类型：`SelectDest`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-8170fd081f` → 本草稿移入 `cases/defect/auto-sqlite-8170fd081f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
