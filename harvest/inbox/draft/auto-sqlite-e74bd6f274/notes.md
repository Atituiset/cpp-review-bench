# auto-sqlite-e74bd6f274

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#5966891a244e59193f3dde5aa2834dc167c8a408](https://github.com/sqlite/sqlite/commit/5966891a244e59193f3dde5aa2834dc167c8a408) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-28 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 18 |
| 编译错误数（gcc syntax-only） | 101（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5966891a244e59193f3dde5aa2834dc167c8a408 (https://github.com/sqlite/sqlite/commit/5966891a244e59193f3dde5aa2834dc167c8a408)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 636；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5966891a244e59193f3dde5aa2834dc167c8a408 Regexp extension: correct case folding of escaped characters and character classes. [bugs:51c3d62ba5|Bug report 2026-12- :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -139,6 +139,7 @@ struct ReCompiled {
   unsigned nAlloc;            /* Slots allocated for aOp[] and aArg[] */
   unsigned mxAlloc;           /* Complexity limit */
   unsigned nDepth;            /* Current nesting depth of "(...)" */
+  int noCase;                 /* True for caseless comparisons */
 };
 
 /* Maximum nesting depth of "(...)" in a pattern.  This bounds the
@@ -185,11 +186,17 @@ static unsigned re_next_char(ReInput *p){
   }
   return c;
 }
-static unsigned re_next_char_nocase(ReInput *p){
-  unsigned c = re_next_char(p);
+
+/* Convert an ASCII upper-case letter to lower case.  Return any other
+** character unchanged.
+*/
+static unsigned re_fold(unsigned c){
   if( c>='A' && c<='Z' ) c += 'a' - 'A';
   return c;
 }
+static unsigned re_next_char_nocase(ReInput *p){
+  return re_fold(re_next_char(p));
+}
 
 /* Return true if c is a perl "word" character:  [A-Za-z0-9_] */
 static int re_word_char(int c){
@@ -400,6 +407,29 @@ static int re_append(ReCompiled *p, int op, int arg){
   return re_insert(p, p->nState, op, arg);
 }
 
+/* Append the character class range c1-c2 to the RE under construction.
+** The end points must not have been case-folded.
+**
+** The input text is folded to lower case for a caseless match.  So if the
+** range includes upper-case letters, the corresponding lower-case letters
+** must also match.
+*/
+static void re_append_range(ReCompiled *p, unsigned c1, unsigned c2){
+  if( p->noCase ){
+    if( c1>c2 || (c1>='A' && c2<='Z') ){
+      /* Folding c1 and c2 is sufficient if both are upper case.  Also do
+      ** this if the range is backwards, so that [a-Z] matches any letter. */
+      c1 = re_fold(c1);
+      c2 = re_fold(c2);
+    }else if( c1<='Z' && c2>='A' ){
+      re_append(p, RE_OP_CC_RANGE, re_fold(c1<'A' ? 'A' : c1));
+      re_append(p, RE_OP_CC_RANGE, re_fold(c2>'Z' ? 'Z' : c2));
+    }
+  }
+  re_append(p, RE_OP_CC_RANGE, c1);
+  re_append(p, RE_OP_CC_RANGE, c2);
+}
+
 /* Make a copy of N opcodes starting at iStart onto the end of the RE
 ** under construction.
 */
@@ -633,19 +663,19 @@ static const char *re_subcompile_string(ReCompiled *p){
         }else{
           re_append(p, RE_OP_CC_INC, 0);
         }
-        while( (c = p->xNextChar(&p->sIn))!=0 ){
+        while( (c = re_next_char(&p->sIn))!=0 ){
           if( c=='[' && rePeek(p)==':' ){
             return "POSIX character classes not supported";
           }
           if( c=='\\' ) c = re_esc_char(p);
           if( rePeek(p)=='-' ){
-            re_append(p, RE_OP_CC_RANGE, c);
+            unsigned c1 = c;        /* Start of the range */
             p->sIn.i++;
-            c = p->xNextChar(&p->sIn);
+            c = re_next_char(&p->sIn);
             if( c=='\\' ) c = re_esc_char(p);
-            re_append(p, RE_OP_CC_RANGE, c);
+            re_append_range(p, c1, c);
           }else{
-            re_append(p, RE_OP_CC_VALUE, c);
+            re_append(p, RE_OP_CC_VALUE, p->noCase ? re_fold(c) : c);
           }
           if( rePeek(p)==']' ){ p->sIn.i++; break; }
         }
@@ -669,7 +699,7 @@ static const char *re_subcompile_string(ReCompiled *p){
           re_append(p, specialOp, 0);
         }else{
           c = re_esc_char(p);
-          re_append(p, RE_OP_MATCH, c);
+          re_append(p, RE_OP_MATCH, p->noCase ? re_fold(c) : c);
         }
         break;
       }
@@ -726,6 +756,7 @@ static const char *re_compile(
     return "out of memory";
   }
   memset(pRe, 0, sizeof(*pRe));
+  pRe->noCase = noCase;
   pRe->xNextChar = noCase ? re_next_char_nocase : re_next_char;
   pRe->mxAlloc = mxRe;
   if( re_resize(pRe, 30) ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memset`
- 外部函数：`sqlite3_realloc64`
- 外部函数：`xNextChar`
- 大写宏：`POSIX`
- 大写宏：`REGEXP`
- 外部类型：`Beginning`
- 外部类型：`Complexity`
- 外部类型：`Current`
- 外部类型：`Make`
- 外部类型：`Match`
- 外部类型：`Maximum`
- 外部类型：`Range`
- 外部类型：`ReCompiled`
- 外部类型：`ReInput`
- 外部类型：`Return`
- 外部类型：`Single`
- 外部类型：`Slots`
- 外部类型：`This`
- 外部类型：`Za`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-e74bd6f274` → 本草稿移入 `cases/defect/auto-sqlite-e74bd6f274/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
