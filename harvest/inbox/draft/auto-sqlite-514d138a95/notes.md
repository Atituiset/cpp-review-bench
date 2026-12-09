# auto-sqlite-514d138a95

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#cde531c7abf6f0e58b4b21757a4f01e76efbb0d0](https://github.com/sqlite/sqlite/commit/cde531c7abf6f0e58b4b21757a4f01e76efbb0d0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 20（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #cde531c7abf6f0e58b4b21757a4f01e76efbb0d0 (https://github.com/sqlite/sqlite/commit/cde531c7abf6f0e58b4b21757a4f01e76efbb0d0)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT cde531c7abf6f0e58b4b21757a4f01e76efbb0d0 In the regexp extension, correct handling of a quantifier that follows another. A '?' is non-greedy (Perl/Tcl-style) and :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -28,6 +28,7 @@
 **     X?      zero or one occurrences of X
 **     X{p,q}  between p and q occurrences of X
 **     X{p,}   p or more occurrences of X
+**     X*?     same as X*.  Likewise X+?, X??, X{p,q}?, and X{p,}?
 **     (X)     match X
 **     X|Y     X or Y
 **     ^X      X occurring at the beginning of the string
@@ -500,6 +501,18 @@ static const char *re_subcompile_re(ReCompiled *p){
   return 0;
 }
 
+/* A quantifier has just been applied to the term that begins at opcode
+** iPrev.  Skip over a "?" that makes the quantifier non-greedy, as in
+** "X*?".  A non-greedy quantifier changes which text is matched but not
+** whether or not there is a match, so "X*?" is the same as "X*" here.
+** Return iPrev, so that a further quantifier, as in "X+*", applies to
+** the whole of "X+" and not only to its last opcode.
+*/
+static int re_end_quantifier(ReCompiled *p, int iPrev){
+  if( rePeek(p)=='?' ) p->sIn.i++;
+  return iPrev;
+}
+
 /* Compile an element of regular expression text (anything that can be
 ** an operand to the "|" operator).  Return NULL on success or a pointer
 ** to the error message if there is a problem.
@@ -540,16 +553,19 @@ static const char *re_subcompile_string(ReCompiled *p){
         if( iPrev<0 ) return "'*' without operand";
         re_insert(p, iPrev, RE_OP_GOTO, p->nState - iPrev + 1);
         re_append(p, RE_OP_FORK, iPrev - p->nState + 1);
+        iStart = re_end_quantifier(p, iPrev);
         break;
       }
       case '+': {
         if( iPrev<0 ) return "'+' without operand";
         re_append(p, RE_OP_FORK, iPrev - p->nState);
+        iStart = re_end_quantifier(p, iPrev);
         break;
       }
       case '?': {
         if( iPrev<0 ) return "'?' without operand";
         re_insert(p, iPrev, RE_OP_FORK, p->nState - iPrev+1);
+        iStart = re_end_quantifier(p, iPrev);
         break;
       }
       case '$': {
@@ -584,6 +600,7 @@ static const char *re_subcompile_string(ReCompiled *p){
         if( c!='}' ) return "unmatched '{'";
         if( !bOpen && n<m ) return "n less than m in '{m,n}'";
         p->sIn.i++;
+        iStart = re_end_quantifier(p, iPrev);
         sz = p->nState - iPrev;
         if( m==0 && bOpen ){
           /* X{0,} is the same as X* */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3_realloc64`
- 外部函数：`text`
- 大写宏：`NULL`
- 大写宏：`REGEXP`
- 外部类型：`Compile`
- 外部类型：`Continue`
- 外部类型：`Jump`
- 外部类型：`ReCompiled`
- 外部类型：`Return`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-514d138a95` → 本草稿移入 `cases/defect/auto-sqlite-514d138a95/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
