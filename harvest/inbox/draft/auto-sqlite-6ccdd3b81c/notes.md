# auto-sqlite-6ccdd3b81c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#3c9c9aea07cb4d5115c3f990c98eda9812f5426a](https://github.com/sqlite/sqlite/commit/3c9c9aea07cb4d5115c3f990c98eda9812f5426a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 46 |
| 编译错误数（gcc syntax-only） | 35（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #3c9c9aea07cb4d5115c3f990c98eda9812f5426a (https://github.com/sqlite/sqlite/commit/3c9c9aea07cb4d5115c3f990c98eda9812f5426a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1695；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 3c9c9aea07cb4d5115c3f990c98eda9812f5426a Earlier detection of corruption in btree pages to avoid problems further :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1692,7 +1692,7 @@ static int defragmentPage(MemPage *pPage, int nMaxFrag){
           if( iFree2+sz2 > usableSize ) return SQLITE_CORRUPT_PAGE(pPage);
           memmove(&data[iFree+sz+sz2], &data[iFree+sz], iFree2-(iFree+sz));
           sz += sz2;
-        }else if( iFree+sz>usableSize ){
+        }else if( iFree+sz>usableSize ){  /* TH3: corrupt140 */
           return SQLITE_CORRUPT_PAGE(pPage);
         }
 
@@ -1873,10 +1873,10 @@ static SQLITE_INLINE int allocateSpace(MemPage *pPage, int nByte, int *pIdx){
     if( top==0 && pPage->pBt->usableSize==65536 ){
       top = 65536;
     }else{
-      return SQLITE_CORRUPT_PAGE(pPage);
+      return SQLITE_CORRUPT_PAGE(pPage); /* TH3: corrupt064 */
     }
   }else if( top>(int)pPage->pBt->usableSize ){
-    return SQLITE_CORRUPT_PAGE(pPage);
+    return SQLITE_CORRUPT_PAGE(pPage);  /* TH3: corrupt153 */
   }
 
   /* If there is enough space between gap and top for one more cell pointer,
@@ -1893,7 +1893,7 @@ static SQLITE_INLINE int allocateSpace(MemPage *pPage, int nByte, int *pIdx){
       assert( pSpace+nByte<=data+pPage->pBt->usableSize );
       *pIdx = g2 = (int)(pSpace-data);
       if( g2<=gap ){
-        return SQLITE_CORRUPT_PAGE(pPage);
+        return SQLITE_CORRUPT_PAGE(pPage); /* TH3: corrupt109 */
       }else{
         return SQLITE_OK;
       }
@@ -1972,7 +1972,7 @@ static int freeSpace(MemPage *pPage, int iStart, int iSize){
     while( (iFreeBlk = get2byte(&data[iPtr]))<iStart ){
       if( iFreeBlk<=iPtr ){
         if( iFreeBlk==0 ) break; /* TH3: corrupt082.100 */
-        return SQLITE_CORRUPT_PAGE(pPage);
+        return SQLITE_CORRUPT_PAGE(pPage); /* TH3: corrupt109, 140, 157 */
       }
       iPtr = iFreeBlk;
     }
@@ -2143,6 +2143,12 @@ static int btreeComputeFreeSpace(MemPage *pPage){
   top = get2byteNotZero(&data[hdr+5]);
   iCellFirst = hdr + 8 + pPage->childPtrSize + 2*pPage->nCell;
   iCellLast = usableSize - 4;
+  if( top<iCellFirst && !sqlite3FaultSim(422) /* 1st of 2 */ ){
+    /* Cell content area overlaps the header or cell pointer array.
+    ** Bypass the current corruption test if fault-sim 422 is enabled, to
+    ** aid in testing of corruption detection downstream. */
+    return SQLITE_CORRUPT_PAGE(pPage);
+  }
 
   /* Compute the total free space on the page
   ** EVIDENCE-OF: R-23588-34450 The two-byte integer at offset 1 gives the
@@ -2165,7 +2171,7 @@ static int btreeComputeFreeSpace(MemPage *pPage){
       }
       next = get2byte(&data[pc]);
       size = get2byte(&data[pc+2]);
-      if( size<4 && sqlite3FaultSim(422)==SQLITE_OK ){
+      if( size<4 && !sqlite3FaultSim(422) /* 2nd of 2 */ ){
         /* Minimum freeblock size is 4.  Enable fault-sim 422 to disable this
         ** check to reach interesting error states.  However, disabling this
         ** check can cause assertion faults due to min-heap overflow.  All
@@ -2194,6 +2200,7 @@ static int btreeComputeFreeSpace(MemPage *pPage){
   ** area, according to the page header, lies within the page.
   */
   if( nFree>usableSize || nFree<iCellFirst ){
+    /* TH3: btree71, corrupt003, 004, 011, 015, 016, 019, ... */
     return SQLITE_CORRUPT_PAGE(pPage);
   }
   pPage->nFree = (u16)(nFree - iCellFirst);
@@ -7706,7 +7713,9 @@ static int rebuildPage(
   assert( nCell>0 );
   assert( i<iEnd );
   j = get2byte(&aData[hdr+5]);
-  if( j>(u32)usableSize ){ j = 0; }
+  if( j>(u32)usableSize ){
+    j = 0;  /* TH3: corrupt157 */
+  }
   memcpy(&pTmp[j], &aData[j], usableSize - j);
 
   assert( pCArray->ixNx[NB*2-1]>i );
@@ -7956,7 +7965,7 @@ static int editPage(
 
   pData = &aData[get2byteNotZero(&aData[hdr+5])];
   if( pData<pBegin ) goto editpage_fail;
-  if( NEVER(pData>pPg->aDataEnd) ) goto editpage_fail;
+  if( pData>pPg->aDataEnd ) goto editpage_fail;
 
   /* Add cells to the start of the page */
   if( iNew<iOld ){
@@ -8022,7 +8031,9 @@ static int editPage(
   return SQLITE_OK;
  editpage_fail:
   /* Unable to edit this page. Rebuild it from scratch instead. */
-  if
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`corruptPageError`
- 外部函数：`get2byte`
- 外部函数：`memcpy`
- 外部函数：`memmove`
- 外部函数：`memset`
- 外部函数：`put2byte`
- 外部函数：`sqlite3BeginBenignMalloc`
- 外部函数：`sqlite3EndBenignMalloc`
- 外部函数：`sqlite3FaultSim`
- 外部函数：`sqlite3PagerFilename`
- 外部函数：`sqlite3PagerTempSpace`
- 外部函数：`sqlite3ReportError`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`xCellSize`
- 大写宏：`BTS_FAST_SECURE`
- 大写宏：`CORRUPT_DB`
- 大写宏：`EVIDENCE`
- 大写宏：`NEVER`
- 大写宏：`SQLITE_CORRUPT`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_WITHIN`
- 大写宏：`TH3`
- 外部类型：`Add`
- 外部类型：`All`
- 外部类型：`CellArray`
- 外部类型：`Compute`
- 外部类型：`Content`
- 外部类型：`Current`
- 外部类型：`Enable`
- 外部类型：`Final`
- 外部类型：`First`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`Loop`
- 外部类型：`MemPage`
- 外部类型：`Minimum`
- 外部类型：`Offset`
- 外部类型：`Overwrite`
- 外部类型：`Pointer`
- 外部类型：`Start`
- 外部类型：`The`
- 外部类型：`Total`
- 外部类型：`Which`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-6ccdd3b81c` → 本草稿移入 `cases/defect/auto-sqlite-6ccdd3b81c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
