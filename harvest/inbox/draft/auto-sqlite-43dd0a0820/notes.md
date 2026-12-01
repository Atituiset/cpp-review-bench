# auto-sqlite-43dd0a0820

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#7deb69c2c6d3a97c5a771ae503f424bb0c810698](https://github.com/sqlite/sqlite/commit/7deb69c2c6d3a97c5a771ae503f424bb0c810698) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 25 |
| 编译错误数（gcc syntax-only） | 34（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #7deb69c2c6d3a97c5a771ae503f424bb0c810698 (https://github.com/sqlite/sqlite/commit/7deb69c2c6d3a97c5a771ae503f424bb0c810698)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2398；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 7deb69c2c6d3a97c5a771ae503f424bb0c810698 Fix another buffer overrun in fts3 when handling corrupt records. And some integer overflows. Issue 6 of report [bugs:/i :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -483,11 +483,14 @@ void sqlite3Fts3Dequote(char *z){
 ** Read a single varint from the doclist at *pp and advance *pp to point
 ** to the first byte past the end of the varint.  Add the value of the varint
 ** to *pVal.
+**
+** The addition is done using unsigned arithmetic, as a corrupt record
+** may contain values that cause signed overflow.
 */
 static void fts3GetDeltaVarint(char **pp, sqlite3_int64 *pVal){
   sqlite3_int64 iVal;
   *pp += sqlite3Fts3GetVarint(*pp, &iVal);
-  *pVal += iVal;
+  *pVal = (sqlite3_int64)((sqlite3_uint64)*pVal + (sqlite3_uint64)iVal);
 }
 
 /*
@@ -2257,21 +2260,30 @@ static int fts3PoslistMerge(
   char *p = *pp;
   char *p1 = *pp1;
   char *p2 = *pp2;
-
+  int iPrevCol1 = 0;   /* Last column consumed from pp1 */
+  int iPrevCol2 = 0;   /* Last column consumed from pp2 */
+
+  /* The code below assumes that, within each input list, column numbers
+  ** are strictly increasing and, within each column, positions are
+  ** strictly increasing. If not, the output may be larger than the
+  ** caller has allowed for (e.g. fts3EvalNearTrim(), which writes the
+  ** output over the input). So treat any violation as corruption. A
+  ** column number of 0x7fffffff is also rejected, as that value is used
+  ** internally to mean end-of-list.  */
   while( *p1 || *p2 ){
     int iCol1;         /* The current column index in pp1 */
     int iCol2;         /* The current column index in pp2 */
 
-    if( *p1==POS_COLUMN ){ 
+    if( *p1==POS_COLUMN ){
       fts3GetVarint32(&p1[1], &iCol1);
-      if( iCol1==0 ) return FTS_CORRUPT_VTAB;
+      if( iCol1<=iPrevCol1 || iCol1==0x7fffffff ) return FTS_CORRUPT_VTAB;
     }
     else if( *p1==POS_END ) iCol1 = 0x7fffffff;
     else iCol1 = 0;
 
     if( *p2==POS_COLUMN ){
       fts3GetVarint32(&p2[1], &iCol2);
-      if( iCol2==0 ) return FTS_CORRUPT_VTAB;
+      if( iCol2<=iPrevCol2 || iCol2==0x7fffffff ) return FTS_CORRUPT_VTAB;
     }
     else if( *p2==POS_END ) iCol2 = 0x7fffffff;
     else iCol2 = 0;
@@ -2283,6 +2295,7 @@ static int fts3PoslistMerge(
       int n = fts3PutColNumber(&p, iCol1);
       p1 += n;
       p2 += n;
+      iPrevCol1 = iPrevCol2 = iCol1;
 
       /* At this point, both p1 and p2 point to the start of column-lists
       ** for the same column (the column with index iCol1 and iCol2).
@@ -2299,21 +2312,28 @@ static int fts3PoslistMerge(
         break;
       }
       do {
-        fts3PutDeltaVarint(&p, &iPrev, (i1<i2) ? i1 : i2); 
+        sqlite3_int64 iOld1 = i1;
+        sqlite3_int64 iOld2 = i2;
+        fts3PutDeltaVarint(&p, &iPrev, (i1<i2) ? i1 : i2);
         iPrev -= 2;
         if( i1==i2 ){
           fts3ReadNextPos(&p1, &i1);
           fts3ReadNextPos(&p2, &i2);
+          if( i1<=iOld1 || i2<=iOld2 ) return FTS_CORRUPT_VTAB;
         }else if( i1<i2 ){
           fts3ReadNextPos(&p1, &i1);
+          if( i1<=iOld1 ) return FTS_CORRUPT_VTAB;
         }else{
           fts3ReadNextPos(&p2, &i2);
+          if( i2<=iOld2 ) return FTS_CORRUPT_VTAB;
         }
       }while( i1!=POSITION_LIST_END || i2!=POSITION_LIST_END );
     }else if( iCol1<iCol2 ){
+      iPrevCol1 = iCol1;
       p1 += fts3PutColNumber(&p, iCol1);
       fts3ColumnlistCopy(&p, &p1);
     }else{
+      iPrevCol2 = iCol2;
       p2 += fts3PutColNumber(&p, iCol2);
       fts3ColumnlistCopy(&p, &p2);
     }
@@ -2326,6 +2346,13 @@ static int fts3PoslistMerge(
   return SQLITE_OK;
 }
 
+/*
+** Return true if X, a value read from a position list before 2 has been
+** subtracted from it, is in range. i.e. if (X-2) is a valid 32-bit token
+** position.
+*/
+#define FTS3_POSVAL_OK(X) ((X)>=2 && (X)<=((sqlite3_int64)0x7fffffff+2))
+
 /*
 ** This function is used to merge two position lists into one. When it is
 ** called, *pp1 and *pp2 must both point to position lists. A position-list is
@@ -2393,9 +2420,14 @@ static int fts3PoslistPhraseMerge(
         p += sqlite3Fts3PutVarint(p, iCol1);
       }
 
-      fts3GetDeltaVarint(&p1, &iPos1); iPos1 -= 2;
-   
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_fts3_nc`
- 外部函数：`column`
- 外部函数：`db`
- 外部函数：`fts3GetVarint32`
- 外部函数：`memcpy`
- 外部函数：`testcase`
- 大写宏：`FTS3_VARINT_MAX`
- 大写宏：`FTS_CORRUPT_VTAB`
- 大写宏：`LARGEST_INT64`
- 大写宏：`OUT`
- 大写宏：`POS_COLUMN`
- 大写宏：`POS_END`
- 大写宏：`SQLITE_OK`
- 外部类型：`Add`
- 外部类型：`At`
- 外部类型：`Number`
- 外部类型：`Output`
- 外部类型：`Pointer`
- 外部类型：`Previous`
- 外部类型：`Read`
- 外部类型：`Refuse`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Value`
- 外部类型：`When`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-43dd0a0820` → 本草稿移入 `cases/defect/auto-sqlite-43dd0a0820/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
