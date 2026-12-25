# auto-sqlite-b3eba6d172

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f267477e451cac63af1fe90666cc50dcb093b548](https://github.com/sqlite/sqlite/commit/f267477e451cac63af1fe90666cc50dcb093b548) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 17 |
| 编译错误数（gcc syntax-only） | 21（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f267477e451cac63af1fe90666cc50dcb093b548 (https://github.com/sqlite/sqlite/commit/f267477e451cac63af1fe90666cc50dcb093b548)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 1774；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f267477e451cac63af1fe90666cc50dcb093b548 Fix the skipping of leading rows that are in no window frame, added by :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1764,14 +1764,14 @@ static void windowAggStep(
   Parse *pParse = p->pParse;
   Vdbe *v = sqlite3GetVdbe(pParse);
   Window *pWin;
+  int iSkip = bInverse ? p->regSkipInv : p->regSkipStep;
   for(pWin=pMWin; pWin; pWin=pWin->pNextWin){
     FuncDef *pFunc = pWin->pWFunc;
     int regArg;
     int nArg = pWin->bExprArgs ? 0 : windowArgCount(pWin);
     int i;
     int addrIf = 0;
     int addrSkip = 0;
-    int iSkip;
 
     assert( bInverse==0 || pWin->eStart!=TK_UNBOUNDED );
 
@@ -1850,10 +1850,10 @@ static void windowAggStep(
         sqlite3VdbeAddOp4(v, OP_CollSeq, 0,0,0, (const char*)pColl, P4_COLLSEQ);
       }
       sqlite3MayAbort(pParse);
-      iSkip = bInverse ? p->regSkipInv : p->regSkipStep;
       if( iSkip ){
-        /* Rows that are in no frame must not reach xStep or xInverse. */
-        addrSkip = sqlite3VdbeAddOp3(v, OP_IfPos, iSkip, 0, 1);
+        /* Rows that are in no frame must not reach xStep or xInverse.
+        ** The counter is decremented once per row, after the loop. */
+        addrSkip = sqlite3VdbeAddOp3(v, OP_IfPos, iSkip, 0, 0);
         VdbeCoverage(v);
       }
       sqlite3VdbeAddOp3(v, bInverse? OP_AggInverse : OP_AggStep,
@@ -1868,6 +1868,12 @@ static void windowAggStep(
 
     if( addrIf ) sqlite3VdbeJumpHere(v, addrIf);
   }
+  if( iSkip ){
+    /* Decrement the count of rows to skip, if it is still positive.
+    ** This happens for every row, whether or not it passes FILTER. */
+    sqlite3VdbeAddOp3(v, OP_IfPos, iSkip, sqlite3VdbeCurrentAddr(v)+1, 1);
+    VdbeCoverage(v);
+  }
 }
 
 /*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3GetVdbe`
- 外部函数：`sqlite3MayAbort`
- 外部函数：`sqlite3VdbeAddOp3`
- 外部函数：`sqlite3VdbeAddOp4`
- 外部函数：`sqlite3VdbeJumpHere`
- 大写宏：`P4_COLLSEQ`
- 大写宏：`TK_UNBOUNDED`
- 外部类型：`ExprList`
- 外部类型：`FuncDef`
- 外部类型：`OP_AggInverse`
- 外部类型：`OP_AggStep`
- 外部类型：`OP_CollSeq`
- 外部类型：`OP_IfPos`
- 外部类型：`Parse`
- 外部类型：`Rows`
- 外部类型：`Vdbe`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-b3eba6d172` → 本草稿移入 `cases/defect/auto-sqlite-b3eba6d172/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
