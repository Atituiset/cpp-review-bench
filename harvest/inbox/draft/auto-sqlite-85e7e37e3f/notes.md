# auto-sqlite-85e7e37e3f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#13c5b8269aa8a3d9fde21dd52f36abd31e403ded](https://github.com/sqlite/sqlite/commit/13c5b8269aa8a3d9fde21dd52f36abd31e403ded) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 35 |
| 编译错误数（gcc syntax-only） | 20（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #13c5b8269aa8a3d9fde21dd52f36abd31e403ded (https://github.com/sqlite/sqlite/commit/13c5b8269aa8a3d9fde21dd52f36abd31e403ded)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2121；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 13c5b8269aa8a3d9fde21dd52f36abd31e403ded Enhance the sum() function so that it keeps the running total of integer :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1944,10 +1944,10 @@ typedef struct SumCtx SumCtx;
 struct SumCtx {
   double rSum;      /* Running sum as as a double */
   double rErr;      /* Error term for Kahan-Babushka-Neumaier summation */
-  i64 iSum;         /* Running sum as a signed integer */
-  i64 cnt;          /* Number of elements summed */
-  u8 approx;        /* True if any non-integer value was input to the sum */
-  u8 ovrfl;         /* Integer overflow seen */
+  i64 iLo;          /* Sum of integer inputs is iHi*2^64 + iLo */
+  i64 iHi;          /* Net number of times iLo has overflowed */
+  i64 nAll;         /* Number of elements summed */
+  i64 nNonInt;      /* Number of non-integer values in the sum */
 };
 
 /*
@@ -2004,15 +2004,94 @@ static void kahanBabuskaNeumaierInit(
   }
 }
 
+/*
+** The exact sum of all integer inputs is iHi*2^64 + iLo, where iLo is
+** a signed 64-bit integer.  This sum cannot overflow because there are
+** fewer than 2^31 inputs.  These routines add iVal to that sum and
+** subtract iVal from it.  The fast path is an ordinary 64-bit add.
+*/
+static void sumAddInt128(SumCtx *p, i64 iVal){
+  i64 x = p->iLo;
+  if( sqlite3AddInt64(&x, iVal) ){
+    x = (i64)((u64)p->iLo + (u64)iVal);
+    p->iHi += iVal>0 ? 1 : -1;
+  }
+  p->iLo = x;
+}
+#ifndef SQLITE_OMIT_WINDOWFUNC
+static void sumSubInt128(SumCtx *p, i64 iVal){
+  i64 x = p->iLo;
+  if( sqlite3SubInt64(&x, iVal) ){
+    x = (i64)((u64)p->iLo - (u64)iVal);
+    p->iHi -= iVal>0 ? 1 : -1;
+  }
+  p->iLo = x;
+}
+#endif
+
+/*
+** Return the double that is nearest to the sum of integer inputs, for
+** the case where that sum does not fit in an i64.  Convert the sum to
+** a 128-bit two's-complement value and take its magnitude.  Then shift
+** the magnitude right until it fits in a u64, keeping any bits shifted
+** out as a sticky low-order bit, so that the conversion to double
+** rounds correctly.
+*/
+static double sumInt128ToDouble(SumCtx *p){
+  u64 h = (u64)p->iHi - (p->iLo<0);
+  u64 l = (u64)p->iLo;
+  int neg = (i64)h<0;
+  double r;
+  if( neg ){
+    l = ~l + 1;
+    h = ~h + (l==0);
+  }
+  r = 1.0;
+  while( h ){
+    l = (l>>1) | (h<<63) | (l&1);
+    h >>= 1;
+    r *= 2.0;
+  }
+  r *= (double)l;
+  return neg ? -r : r;
+}
+
+/*
+** Initialize the Kahan-Babuska-Neumaier sum from the sum of integer
+** inputs.  This happens when the first non-integer value is added.
+*/
+static void sumInitApprox(SumCtx *p){
+  kahanBabuskaNeumaierInit(p, p->iLo);
+  if( p->iHi ){
+    kahanBabuskaNeumaierStep(p, (double)p->iHi * 18446744073709551616.0);
+  }
+}
+
+/*
+** Return the sum of all inputs as a double.
+*/
+static double sumAsDouble(SumCtx *p){
+  double r;
+  if( p->nNonInt ){
+    r = p->rSum;
+    if( !sqlite3IsOverflow(p->rErr) ) r += p->rErr;
+  }else if( p->iHi==0 ){
+    r = (double)p->iLo;
+  }else{
+    r = sumInt128ToDouble(p);
+  }
+  return r;
+}
+
 /*
 ** Routines used to compute the sum, average, and total.
 **
 ** The SUM() function follows the (broken) SQL standard which means
 ** that it returns NULL if it sums over no inputs.  TOTAL returns
 ** 0.0 in that case.  In addition, TOTAL always returns a float where
-** SUM might return an integer if it never encounters a floating point
-** value.  TOTAL never fails, but SUM might throw an exception if
-** it overflows an integer.
+** SUM might return an integer if all inputs are integers.  If all
+** inputs are integers but the sum does not fit in a 64-bit signed
+** integer, then SUM returns the nearest floating point value.
 */
 static void sumStep(sqlite3_context *context, int argc, sqlite3_value **argv){
   SumCtx *p;
@@ -2022,57 +2101,19 @@ static void sumStep(sqlite3_context *context, int argc, sqlite3_value **argv){
   p = sqlite3_aggregate_context(context, sizeof(*p));
   type = sqlite3_value_numeric_type(argv[0]);
   if( p && type!=SQLITE_NULL ){
-    p->cnt++;
-    if( p->approx==0 ){
-      if( type!=SQLITE_INTEGER ){
-        kahanBabuskaNeumaierInit(p, p->iSum);
-        p->approx = 1
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fabs`
- 外部函数：`sqlite3AddInt64`
- 外部函数：`sqlite3IsOverflow`
- 外部函数：`sqlite3SubInt64`
- 外部函数：`sqlite3_aggregate_context`
- 外部函数：`sqlite3_result_double`
- 外部函数：`sqlite3_result_error`
- 外部函数：`sqlite3_result_int64`
- 外部函数：`sqlite3_value_double`
- 外部函数：`sqlite3_value_int64`
- 外部函数：`sqlite3_value_numeric_type`
- 大写宏：`ALWAYS`
- 大写宏：`LARGEST_INT64`
- 大写宏：`NULL`
- 大写宏：`SMALLEST_INT64`
- 大写宏：`SQL`
- 大写宏：`SQLITE_INTEGER`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OMIT_WINDOWFUNC`
- 大写宏：`SUM`
- 大写宏：`TOTAL`
- 外部类型：`Babushka`
- 外部类型：`Babuska`
- 外部类型：`Error`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Integer`
- 外部类型：`Kahan`
- 外部类型：`Neumaier`
- 外部类型：`Number`
- 外部类型：`Routines`
- 外部类型：`Running`
- 外部类型：`SumCtx`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`True`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-85e7e37e3f` → 本草稿移入 `cases/defect/auto-sqlite-85e7e37e3f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
