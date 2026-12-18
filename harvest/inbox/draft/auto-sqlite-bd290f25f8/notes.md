# auto-sqlite-bd290f25f8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#2ac0b13778918b04ea75f04a6e144d83a80ce889](https://github.com/sqlite/sqlite/commit/2ac0b13778918b04ea75f04a6e144d83a80ce889) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2ac0b13778918b04ea75f04a6e144d83a80ce889 (https://github.com/sqlite/sqlite/commit/2ac0b13778918b04ea75f04a6e144d83a80ce889)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 23（原始 PR diff 行 275；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2ac0b13778918b04ea75f04a6e144d83a80ce889 Merge trunk into the wasm-rework-2026 branch. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -203,6 +203,7 @@ sqlite3_int64 sqlite3_incomplete(const char *zSql){
       case '\r':
       case '\t':
       case '\n':
+      case '\v':
       case '\f': {  /* White space is ignored */
         token = tkWS;
         break;
@@ -258,6 +259,37 @@ sqlite3_int64 sqlite3_incomplete(const char *zSql){
         token = tkOTHER;
         break;
       }
+      case '$':     /* Variables.  This must match sqlite3GetToken(). */
+      case '@':
+      case ':':
+      case '#': {
+#ifdef SQLITE_EBCDIC
+        unsigned char c;     /* for IdChar() */
+#endif
+        int i;
+        int n = 0;
+        for(i=1; zSql[i]; i++){
+          if( IdChar((u8)zSql[i]) ){
+            n++;
+#ifndef SQLITE_OMIT_TCL_VARIABLE
+          }else if( zSql[i]=='(' && n>0 ){
+            /* Quotes and semicolons inside of "$x(...)" are not special */
+            do{
+              i++;
+            }while( zSql[i] && !sqlite3Isspace(zSql[i]) && zSql[i]!=')' );
+            if( zSql[i]==')' ) i++;
+            break;
+          }else if( zSql[i]==':' && zSql[i+1]==':' ){
+            i++;
+#endif
+          }else{
+            break;
+          }
+        }
+        zSql += i-1;
+        token = tkOTHER;
+        break;
+      }
       case '(': {
         nParen++;
         token = tkOTHER;
@@ -272,7 +304,11 @@ sqlite3_int64 sqlite3_incomplete(const char *zSql){
 #ifdef SQLITE_EBCDIC
         unsigned char c;
 #endif
-        if( IdChar((u8)*zSql) ){
+        if( (u8)zSql[0]==0xef && (u8)zSql[1]==0xbb && (u8)zSql[2]==0xbf ){
+          /* A byte-order mark is white space */
+          zSql += 2;
+          token = tkWS;
+        }else if( IdChar((u8)*zSql) ){
           /* Keywords and unquoted identifiers */
           int nId;
           for(nId=1; IdChar(zSql[nId]); nId++){}
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`SQLITE_EBCDIC`
- 外部类型：`Keywords`
- 外部类型：`White`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-bd290f25f8` → 本草稿移入 `cases/defect/auto-sqlite-bd290f25f8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
