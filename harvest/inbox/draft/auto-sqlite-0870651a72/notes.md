# auto-sqlite-0870651a72

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f95832f6c2d14dee5e2a83e047e4da5b053f38c2](https://github.com/sqlite/sqlite/commit/f95832f6c2d14dee5e2a83e047e4da5b053f38c2) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f95832f6c2d14dee5e2a83e047e4da5b053f38c2 (https://github.com/sqlite/sqlite/commit/f95832f6c2d14dee5e2a83e047e4da5b053f38c2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 6256；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f95832f6c2d14dee5e2a83e047e4da5b053f38c2 Small size reduction and performance increase in sqlite3BtreeIndexMoveTo() :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -6153,7 +6153,8 @@ int sqlite3BtreeIndexMoveto(
   assert( pCur->curIntKey==0 );
   assert( pIdxKey!=0 );
   for(;;){
-    int lwr, upr, idx, c;
+    uptr lwr, upr, idx;  /* Binary search over cells lwr through upr-1 */
+    int c;
     Pgno chldPg;
     MemPage *pPage = pCur->pPage;
     u8 *pCell;                          /* Pointer to current cell in pPage */
@@ -6167,8 +6168,8 @@ int sqlite3BtreeIndexMoveto(
     assert( pPage->nCell>0 );
     assert( pPage->intKey==0 );
     lwr = 0;
-    upr = pPage->nCell-1;
-    idx = upr>>1; /* idx = (lwr+upr)/2; */
+    upr = pPage->nCell;
+    idx = (upr-1)>>1;  /* idx = (lwr+upr-1)/2 */
     for(;;){
       int nCell;  /* Size of the pCell cell in bytes */
       pCell = findCellPastPtr(pPage, idx);
@@ -6244,7 +6245,7 @@ int sqlite3BtreeIndexMoveto(
       if( c<0 ){
         lwr = idx+1;
       }else if( c>0 ){
-        upr = idx-1;
+        upr = idx;
       }else{
         assert( c==0 );
         *pRes = 0;
@@ -6253,11 +6254,10 @@ int sqlite3BtreeIndexMoveto(
         if( pIdxKey->errCode ) rc = SQLITE_CORRUPT_BKPT;
         goto moveto_index_finish;
       }
-      if( lwr>upr ) break;
-      assert( lwr+upr>=0 );
-      idx = (lwr+upr)>>1;  /* idx = (lwr+upr)/2 */
+      if( lwr>=upr ) break;
+      idx = (lwr+upr-1)>>1;  /* idx = (lwr+upr-1)/2 */
     }
-    assert( lwr==upr+1 || (pPage->intKey && !pPage->leaf) );
+    assert( lwr==upr || (pPage->intKey && !pPage->leaf) );
     assert( pPage->isInit );
     if( pPage->leaf ){
       assert( pCur->ix<pCur->pPage->nCell || CORRUPT_DB );
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`findCellPastPtr`
- 外部函数：`get2byteAligned`
- 大写宏：`CORRUPT_DB`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 外部类型：`MemPage`
- 外部类型：`Pgno`
- 外部类型：`Pointer`
- 外部类型：`Size`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0870651a72` → 本草稿移入 `cases/defect/auto-sqlite-0870651a72/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
