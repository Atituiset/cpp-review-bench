# auto-sqlite-b79ac2c5cf

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#974f0c66d7ff5829d1e9dbb3c33f6a3dac7457bd](https://github.com/sqlite/sqlite/commit/974f0c66d7ff5829d1e9dbb3c33f6a3dac7457bd) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 39 |
| 编译错误数（gcc syntax-only） | 28（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #974f0c66d7ff5829d1e9dbb3c33f6a3dac7457bd (https://github.com/sqlite/sqlite/commit/974f0c66d7ff5829d1e9dbb3c33f6a3dac7457bd)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 8215；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 974f0c66d7ff5829d1e9dbb3c33f6a3dac7457bd Treat an SQLITE_IGNORE return from the authorizer for SQLITE_SELECT as  :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -7710,6 +7710,18 @@ static int countOfViewOptimization(Parse *pParse, Select *p){
     pSub = pSub->pPrior;                              /* Repeat over compound */
   }while( pSub );
 
+#ifndef SQLITE_OMIT_AUTHORIZATION
+  /* Authorize the view or subquery, as it is never coded by itself */
+  {
+    const char *zSavedAuthContext = pParse->zAuthContext;
+    int rc;
+    pParse->zAuthContext = pFrom->zName;
+    rc = sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0);
+    pParse->zAuthContext = zSavedAuthContext;
+    if( rc ) return 0;
+  }
+#endif
+
   /* If we reach this point then it is OK to perform the transformation */
 
   db = pParse->db;
@@ -7897,7 +7909,10 @@ static SQLITE_NOINLINE void existsToJoin(
         ** else in the tree, and in this case it is important that it use
         ** a unique cursor number.  */
         sqlite3 *db = pParse->db;
-        int *aCsrMap = sqlite3DbMallocZero(db, (pParse->nTab+2)*sizeof(int));
+        int *aCsrMap;
+        /* Authorize the subquery here, since it is never coded by itself */
+        if( sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0) ) return;
+        aCsrMap = sqlite3DbMallocZero(db, (pParse->nTab+2)*sizeof(int));
         if( aCsrMap==0 ) return;
         aCsrMap[0] = (pParse->nTab+1);
         renumberCursors(pParse, pSub, -1, aCsrMap);
@@ -8182,7 +8197,6 @@ int sqlite3Select(
   SelectDest *pDest      /* What to do with the query results */
 ){
   int i, j;              /* Loop counters */
-  int rx;                /* Value returned by subroutine calls */
   WhereInfo *pWInfo;     /* Return from sqlite3WhereBegin() */
   Vdbe *v;               /* The virtual machine under construction */
   int isAgg;             /* True for select lists like "count(*)" */
@@ -8207,19 +8221,7 @@ int sqlite3Select(
     return 1;
   }
   assert( db->mallocFailed==0 );
-  rx = sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0);
-  if( rx ){
-    if( rx==SQLITE_IGNORE ){
-      /* If authorizer disallows this SELECT, treat it as a SELECT that
-      ** returns no rows, so that callers still get a usable result. */
-      if( pDest->eDest==SRT_EphemTab ){
-        sqlite3VdbeAddOp2(v, OP_OpenEphemeral,pDest->iSDParm,p->pEList->nExpr);
-      }
-      return 0;
-    }else{
-      return 1;
-    }
-  }
+  if( sqlite3AuthCheck(pParse, SQLITE_SELECT, 0, 0, 0) ) return 1;
 #if TREETRACE_ENABLED
   TREETRACE(0x1,pParse,p, ("begin processing:\n", pParse->addrExplain));
   if( sqlite3TreeTrace & 0x10000 ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`count`
- 外部函数：`memset`
- 外部函数：`sqlite3AuthCheck`
- 外部函数：`sqlite3DbMallocZero`
- 外部函数：`sqlite3VdbeAddOp2`
- 外部函数：`sqlite3WalkSelect`
- 外部函数：`sqlite3WhereBegin`
- 外部函数：`testcase`
- 大写宏：`FROM`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_IGNORE`
- 大写宏：`SQLITE_SELECT`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_IF_NULL_ROW`
- 大写宏：`TREETRACE`
- 大写宏：`TREETRACE_ENABLED`
- 外部类型：`Array`
- 外部类型：`EP_InnerON`
- 外部类型：`EP_OuterON`
- 外部类型：`Expr`
- 外部类型：`If`
- 外部类型：`Loop`
- 外部类型：`OP_OpenEphemeral`
- 外部类型：`Parse`
- 外部类型：`Repeat`
- 外部类型：`Return`
- 外部类型：`SRT_EphemTab`
- 外部类型：`Select`
- 外部类型：`SelectDest`
- 外部类型：`SrcItem`
- 外部类型：`SrcList`
- 外部类型：`The`
- 外部类型：`True`
- 外部类型：`Value`
- 外部类型：`Vdbe`
- 外部类型：`WRC_Continue`
- 外部类型：`Walker`
- 外部类型：`What`
- 外部类型：`WhereInfo`
- 外部类型：`Working`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-b79ac2c5cf` → 本草稿移入 `cases/defect/auto-sqlite-b79ac2c5cf/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
