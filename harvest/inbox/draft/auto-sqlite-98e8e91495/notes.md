# auto-sqlite-98e8e91495

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#002a9ab0b6f5e3c3fb9c49832db6d914e476540d](https://github.com/sqlite/sqlite/commit/002a9ab0b6f5e3c3fb9c49832db6d914e476540d) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 24 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #002a9ab0b6f5e3c3fb9c49832db6d914e476540d (https://github.com/sqlite/sqlite/commit/002a9ab0b6f5e3c3fb9c49832db6d914e476540d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 408；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 002a9ab0b6f5e3c3fb9c49832db6d914e476540d Only REAL affinity preserves the sign of -0.0. INTEGER and NUMERIC affinity :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -342,12 +342,14 @@ static int alsoAnInt(Mem *pRec, double rValue, i64 *piValue){
 ** looks like a number, convert it into a number.  If it does not
 ** look like a number, leave it alone.
 **
-** If the bTryForInt flag is true, then extra effort is made to give
+** If bTryForInt is non-zero, then extra effort is made to give
 ** an integer representation.  Strings that look like floating point
 ** values but which have no fractional component (example: '48.00')
-** will have a MEM_Int representation when bTryForInt is true.
+** will have a MEM_Int representation when bTryForInt is non-zero.
+** A non-zero bTryForInt is passed as the flags argument to
+** sqlite3VdbeIntegerAffinity() and should include INTAFF_FROMTEXT.
 **
-** If bTryForInt is false, then if the input string contains a decimal
+** If bTryForInt is zero, then if the input string contains a decimal
 ** point or exponential notation, the result is only MEM_Real, even
 ** if there is an exact integer representation of the quantity.
 */
@@ -363,7 +365,7 @@ static void applyNumericAffinity(Mem *pRec, int bTryForInt){
   }else{
     pRec->u.r = rValue;
     pRec->flags |= MEM_Real;
-    if( bTryForInt ) sqlite3VdbeIntegerAffinity(pRec, 1);
+    if( bTryForInt ) sqlite3VdbeIntegerAffinity(pRec, bTryForInt);
   }
   /* TEXT->NUMERIC is many->one.  Hence, it is important to invalidate the
   ** string representation after computing a numeric equivalent, because the
@@ -404,10 +406,14 @@ static void applyAffinity(
     assert( affinity==SQLITE_AFF_INTEGER || affinity==SQLITE_AFF_REAL
              || affinity==SQLITE_AFF_NUMERIC || affinity==SQLITE_AFF_FLEXNUM );
     if( (pRec->flags & MEM_Int)==0 ){ /*OPTIMIZATION-IF-FALSE*/
+      /* Only REAL affinity preserves the sign of -0.0 */
+      int eFlags = affinity==SQLITE_AFF_REAL ? INTAFF_KEEPNEGZERO : 0;
       if( (pRec->flags & (MEM_Real|MEM_IntReal))==0 ){
-        if( pRec->flags & MEM_Str ) applyNumericAffinity(pRec,1);
+        if( pRec->flags & MEM_Str ){
+          applyNumericAffinity(pRec, INTAFF_FROMTEXT|eFlags);
+        }
       }else if( affinity<=SQLITE_AFF_REAL ){
-        sqlite3VdbeIntegerAffinity(pRec, 0);
+        sqlite3VdbeIntegerAffinity(pRec, eFlags);
       }
     }
   }else if( affinity==SQLITE_AFF_TEXT ){
@@ -5733,7 +5739,7 @@ case OP_SeekRowid: {        /* jump0, in3, ncycle */
     ** parts of the prepared statement. */
     Mem x = pIn3[0];
     if( (x.flags & (MEM_Str|MEM_Int|MEM_Real|MEM_IntReal))==MEM_Str ){
-      applyNumericAffinity(&x, 1);
+      applyNumericAffinity(&x, INTAFF_FROMTEXT);
     }
     if( x.flags & MEM_Int ){
       iKey = x.u.i;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`applyNumericAffinity`
- 外部函数：`assert`
- 外部函数：`sqlite3Atoi64`
- 外部函数：`sqlite3MemRealValueRC`
- 外部函数：`sqlite3RealSameAsInt`
- 外部函数：`sqlite3RealToI64`
- 外部函数：`sqlite3VdbeIntegerAffinity`
- 大写宏：`FALSE`
- 大写宏：`NUMERIC`
- 大写宏：`OPTIMIZATION`
- 大写宏：`SQLITE_AFF_FLEXNUM`
- 大写宏：`SQLITE_AFF_INTEGER`
- 大写宏：`SQLITE_AFF_NUMERIC`
- 大写宏：`SQLITE_AFF_REAL`
- 大写宏：`SQLITE_AFF_TEXT`
- 大写宏：`TEXT`
- 外部类型：`Hence`
- 外部类型：`If`
- 外部类型：`MEM_Int`
- 外部类型：`MEM_IntReal`
- 外部类型：`MEM_Real`
- 外部类型：`MEM_Str`
- 外部类型：`Mem`
- 外部类型：`Strings`
- 外部类型：`Ticket`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-98e8e91495` → 本草稿移入 `cases/defect/auto-sqlite-98e8e91495/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
