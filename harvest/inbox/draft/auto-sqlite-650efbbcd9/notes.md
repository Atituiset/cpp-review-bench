# auto-sqlite-650efbbcd9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#5cd2f2011794e0d989d143c75c796e567b5dc3c4](https://github.com/sqlite/sqlite/commit/5cd2f2011794e0d989d143c75c796e567b5dc3c4) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 2 |
| 编译错误数（gcc syntax-only） | 20（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5cd2f2011794e0d989d143c75c796e567b5dc3c4 (https://github.com/sqlite/sqlite/commit/5cd2f2011794e0d989d143c75c796e567b5dc3c4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 13（原始 PR diff 行 1011；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5cd2f2011794e0d989d143c75c796e567b5dc3c4 Fixes to the delta virtual table extension based on [bugs:6697a7a0eb|bug report 2026-12-03T13:39:43Z]. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -904,31 +904,38 @@ static int deltaparsevtabNext(sqlite3_vtab_cursor *cur){
   const char *z;
   int i = 0;
 
-  pCur->iCursor = pCur->iNext;
-  if( pCur->iCursor >= pCur->nDelta ){
-    pCur->eOp = DELTAPARSE_OP_ERROR;
-    pCur->iNext = pCur->nDelta;
+  if( pCur->eOp==DELTAPARSE_OP_CHECKSUM || pCur->eOp==DELTAPARSE_OP_ERROR ){
+    /* A CHECKSUM or ERROR row is always the last row */
+    pCur->eOp = DELTAPARSE_OP_EOF;
     return SQLITE_OK;
   }
+  pCur->iCursor = pCur->iNext;
+  assert( pCur->iCursor<=pCur->nDelta );
   z = pCur->aDelta + pCur->iCursor;
   i = pCur->nDelta - pCur->iCursor;
   pCur->a1 = deltaGetInt(&z, &i);
   switch( i>0 ? z[0] : 0 ){
     case '@': {
       z++;
       i--;
-      if( pCur->iNext>=pCur->nDelta ){
+      pCur->a2 = deltaGetInt(&z, &i);
+      if( i<=0 || z[0]!=',' ){
+        /* ERROR: copy command not terminated by ',' */
         pCur->eOp = DELTAPARSE_OP_ERROR;
-        pCur->iNext = pCur->nDelta;
         break;
       }
-      pCur->a2 = deltaGetInt(&z, &i);
       pCur->eOp = DELTAPARSE_OP_COPY;
       pCur->iNext = PTR_DIFF(&z[1],pCur->aDelta);
       break;
     }
     case ':': {
       z++;
+      i--;
+      if( pCur->a1>(unsigned int)i ){
+        /* ERROR: insert count exceeds size of delta */
+        pCur->eOp = DELTAPARSE_OP_ERROR;
+        break;
+      }
       pCur->a2 = (unsigned int)(z - pCur->aDelta);
       pCur->eOp = DELTAPARSE_OP_INSERT;
       pCur->iNext = PTR_DIFF(&z[pCur->a1],pCur->aDelta);
@@ -940,15 +947,15 @@ static int deltaparsevtabNext(sqlite3_vtab_cursor *cur){
       break;
     }
     default: {
-      if( pCur->iNext==pCur->nDelta ){
-        pCur->eOp = DELTAPARSE_OP_EOF;
-      }else{
-        pCur->eOp = DELTAPARSE_OP_ERROR;
-        pCur->iNext = pCur->nDelta;
-      }
+      /* ERROR: unknown delta operator or unterminated delta */
+      pCur->eOp = DELTAPARSE_OP_ERROR;
       break;
     }
   }
+  if( pCur->eOp==DELTAPARSE_OP_ERROR ){
+    pCur->a1 = (unsigned int)PTR_DIFF(z,pCur->aDelta);
+    pCur->iNext = pCur->nDelta;
+  }
   return SQLITE_OK;
 }
 
@@ -1008,7 +1015,7 @@ static int deltaparsevtabRowid(sqlite3_vtab_cursor *cur, sqlite_int64 *pRowid){
 */
 static int deltaparsevtabEof(sqlite3_vtab_cursor *cur){
   deltaparsevtab_cursor *pCur = (deltaparsevtab_cursor*)cur;
-  return pCur->eOp==DELTAPARSE_OP_EOF || pCur->iCursor>=pCur->nDelta;
+  return pCur->eOp==DELTAPARSE_OP_EOF;
 }
 
 /*
@@ -1025,7 +1032,8 @@ static int deltaparsevtabFilter(
   deltaparsevtab_cursor *pCur = (deltaparsevtab_cursor *)pVtabCursor;
   const char *a;
   int i = 0;
-  pCur->eOp = DELTAPARSE_OP_ERROR;
+  pCur->eOp = DELTAPARSE_OP_EOF;
+  pCur->iCursor = 0;
   if( idxNum!=1 ){
     return SQLITE_OK;
   }
@@ -1047,8 +1055,10 @@ static int deltaparsevtabFilter(
   pCur->eOp = DELTAPARSE_OP_SIZE;
   pCur->a1 = deltaGetInt(&a, &i);
   if( i<=0 || a[0]!='\n' ){
+    /* ERROR: size integer not terminated by "\n" */
     pCur->eOp = DELTAPARSE_OP_ERROR;
-    pCur->a1 = pCur->a2 = 0;
+    pCur->a1 = (unsigned int)PTR_DIFF(a,pCur->aDelta);
+    pCur->a2 = 0;
     pCur->iNext = pCur->nDelta;
     return SQLITE_OK;
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`SQLITE_OK`
- 外部类型：`deltaparsevtab_cursor`
- 外部类型：`intptr_t`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-sqlite-650efbbcd9` → 本草稿移入 `cases/defect/auto-sqlite-650efbbcd9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
