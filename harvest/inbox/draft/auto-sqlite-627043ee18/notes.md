# auto-sqlite-627043ee18

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0](https://github.com/sqlite/sqlite/commit/8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-28 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 23 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0 (https://github.com/sqlite/sqlite/commit/8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 8190；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8a76202d64b84b0fb2a4f28b7b7e228b3fd328a0 Renumber SRT_Discard so that a trigger-step :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1395,7 +1395,7 @@ static void selectInnerLoop(
       testcase( eDest==SRT_Output );
       assert( eDest==SRT_Set || eDest==SRT_Mem
            || eDest==SRT_Coroutine || eDest==SRT_Output
-           || eDest==SRT_Upfrom );
+           || eDest==SRT_Upfrom || eDest==SRT_Discard );
     }
     sRowLoadInfo.regResult = regResult;
     sRowLoadInfo.ecelFlags = ecelFlags;
@@ -1642,6 +1642,10 @@ static void selectInnerLoop(
     */
     default: {
       assert( eDest==SRT_Discard );
+      if( pSort ){
+        pushOntoSorter(pParse, pSort, p, regResult, regOrig, nResultCol,
+                       nPrefixReg);
+      }
       break;
     }
 #endif
@@ -1996,6 +2000,9 @@ static void generateSortTail(
       }
       break;
     }
+    case SRT_Discard: {
+      break;
+    }
     default: {
       assert( eDest==SRT_Output || eDest==SRT_Coroutine );
       testcase( eDest==SRT_Output );
@@ -8187,7 +8194,7 @@ int sqlite3Select(
   assert( p->pOrderBy==0 || pDest->eDest!=SRT_DistQueue );
   assert( p->pOrderBy==0 || pDest->eDest!=SRT_Queue );
   if( IgnorableDistinct(pDest) ){
-    assert(pDest->eDest==SRT_Exists     || pDest->eDest==SRT_Discard ||
+    assert(pDest->eDest==SRT_Exists     ||
            pDest->eDest==SRT_DistQueue  || pDest->eDest==SRT_DistFifo );
     /* All of these destinations are also able to ignore the ORDER BY clause */
     if( p->pOrderBy ){
@@ -8202,14 +8209,10 @@ int sqlite3Select(
     }
     /* Do not ignore DISTINCT for an EXISTS subquery with an OFFSET clause.
     ** In this case the OFFSET must be applied after duplicates are discarded,
-    ** so the DISTINCT is required.  Likewise, do not ignore DISTINCT for a
-    ** trigger step (SRT_Discard) with a LIMIT, since the DISTINCT then
-    ** determines which rows are computed, and computing a row can have
-    ** side effects such as RAISE(). */
-    if( (pDest->eDest!=SRT_Exists
-       || (ALWAYS(p->pLimit!=0) && p->pLimit->pRight==0))
-        /* ^^^^^^-- because tag-202611101908 and SRT_Exists set nowhere else */
-     && (pDest->eDest!=SRT_Discard || p->pLimit==0)
+    ** so the DISTINCT is required. */
+    if( pDest->eDest!=SRT_Exists
+     || (ALWAYS(p->pLimit!=0) && p->pLimit->pRight==0)
+      /* ^^^^^^-- because tag-202611101908 and SRT_Exists set nowhere else */
     ){
       p->selFlags &= ~(u32)SF_Distinct;
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`testcase`
- 大写宏：`ALWAYS`
- 大写宏：`DISTINCT`
- 大写宏：`EXISTS`
- 大写宏：`LIMIT`
- 大写宏：`OFFSET`
- 大写宏：`ORDER`
- 大写宏：`RAISE`
- 外部类型：`All`
- 外部类型：`Do`
- 外部类型：`In`
- 外部类型：`Likewise`
- 外部类型：`SF_Distinct`
- 外部类型：`SRT_Coroutine`
- 外部类型：`SRT_Discard`
- 外部类型：`SRT_DistFifo`
- 外部类型：`SRT_DistQueue`
- 外部类型：`SRT_Exists`
- 外部类型：`SRT_Mem`
- 外部类型：`SRT_Output`
- 外部类型：`SRT_Queue`
- 外部类型：`SRT_Set`
- 外部类型：`SRT_Upfrom`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-627043ee18` → 本草稿移入 `cases/defect/auto-sqlite-627043ee18/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
