# auto-sqlite-3f3da335a8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0587294875d92864a54249715af04f59ce790d3a](https://github.com/sqlite/sqlite/commit/0587294875d92864a54249715af04f59ce790d3a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-25 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0587294875d92864a54249715af04f59ce790d3a (https://github.com/sqlite/sqlite/commit/0587294875d92864a54249715af04f59ce790d3a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 411；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0587294875d92864a54249715af04f59ce790d3a Use a binary search, rather than a linear search, to find phrase instances :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -403,12 +403,31 @@ static int fts5SnippetScore(
   int nInst;
   int nScore = 0;
   int iLast = 0;
+  int lo, hi;                     /* Bounds for the binary search */
   sqlite3_int64 iEnd = (sqlite3_int64)iPos + nToken;
 
   rc = pApi->xInstCount(pFts, &nInst);
-  for(i=0; i<nInst && rc==SQLITE_OK; i++){
+
+  /* Instances are sorted by column and then by offset.  Use a binary
+  ** search to find the first instance at or after offset iPos of column
+  ** iCol, so that the cost does not grow with the number of instances
+  ** outside of the snippet. */
+  lo = 0;
+  hi = nInst;
+  while( lo<hi && rc==SQLITE_OK ){
+    int iMid = lo + (hi-lo)/2;
+    rc = pApi->xInst(pFts, iMid, &ip, &ic, &iOff);
+    if( ic<iCol || (ic==iCol && iOff<iPos) ){
+      lo = iMid+1;
+    }else{
+      hi = iMid;
+    }
+  }
+
+  for(i=lo; i<nInst && rc==SQLITE_OK; i++){
     rc = pApi->xInst(pFts, i, &ip, &ic, &iOff);
-    if( rc==SQLITE_OK && ic==iCol && iOff>=iPos && iOff<iEnd ){
+    if( rc!=SQLITE_OK || ic>iCol || (ic==iCol && iOff>=iEnd) ) break;
+    if( ic==iCol && iOff>=iPos ){
       nScore += (aSeen[ip] ? 1 : 1000);
       aSeen[ip] = 1;
       if( iFirst<0 ) iFirst = iOff;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`xInst`
- 外部函数：`xInstCount`
- 大写宏：`SQLITE_OK`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3f3da335a8` → 本草稿移入 `cases/defect/auto-sqlite-3f3da335a8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
