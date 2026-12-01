# auto-sqlite-6227f85b20

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#617b87343334a032cee39b2fe4247c81bedb48b6](https://github.com/sqlite/sqlite/commit/617b87343334a032cee39b2fe4247c81bedb48b6) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 18 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #617b87343334a032cee39b2fe4247c81bedb48b6 (https://github.com/sqlite/sqlite/commit/617b87343334a032cee39b2fe4247c81bedb48b6)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 162；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 617b87343334a032cee39b2fe4247c81bedb48b6 Harden the bytecode() and tables_used() virtual tables against malicious :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -37,7 +37,6 @@ struct bytecodevtab_cursor {
   int needFinalize;          /* Cursors owns pStmt and must finalize it */
   int showSubprograms;       /* Provide a listing of subprograms */
   Op *aOp;                   /* Operand array */
-  char *zP4;                 /* Rendered P4 value */
   const char *zType;         /* tables_used.type */
   const char *zSchema;       /* tables_used.schema */
   const char *zName;         /* tables_used.name */
@@ -127,8 +126,6 @@ static int bytecodevtabOpen(sqlite3_vtab *p, sqlite3_vtab_cursor **ppCursor){
 ** Clear all internal content from a bytecodevtab cursor.
 */
 static void bytecodevtabCursorClear(bytecodevtab_cursor *pCur){
-  sqlite3_free(pCur->zP4);
-  pCur->zP4 = 0;
   sqlite3VdbeMemRelease(&pCur->sub);
   sqlite3VdbeMemSetNull(&pCur->sub);
   if( pCur->needFinalize ){
@@ -159,10 +156,6 @@ static int bytecodevtabNext(sqlite3_vtab_cursor *cur){
   bytecodevtab_cursor *pCur = (bytecodevtab_cursor*)cur;
   bytecodevtab *pTab = (bytecodevtab*)cur->pVtab;
   int rc;
-  if( pCur->zP4 ){
-    sqlite3_free(pCur->zP4);
-    pCur->zP4 = 0;
-  }
   if( pCur->zName ){
     pCur->zName = 0;
     pCur->zType = 0;
@@ -203,6 +196,10 @@ static int bytecodevtabColumn(
   bytecodevtab_cursor *pCur = (bytecodevtab_cursor*)cur;
   bytecodevtab *pVTab = (bytecodevtab*)cur->pVtab;
   Op *pOp = pCur->aOp + pCur->iAddr;
+  if( ((Vdbe*)pCur->pStmt)->expired==1 ){
+    sqlite3_result_text(ctx, "schema change", -1, SQLITE_STATIC);
+    return SQLITE_SCHEMA;
+  }
   if( pVTab->bTablesUsed ){
     if( i==4 ){
       i = 8;
@@ -271,16 +268,15 @@ static int bytecodevtabColumn(
       break;
     case 5:   /* p4 */
     case 7:   /* comment */
-      if( pCur->zP4==0 ){
-        pCur->zP4 = sqlite3VdbeDisplayP4(pVTab->db, pOp);
-      }
+      char *zP4 = sqlite3VdbeDisplayP4(pVTab->db, pOp);
       if( i==5 ){
-        sqlite3_result_text(ctx, pCur->zP4, -1, SQLITE_STATIC);
+        sqlite3_result_text(ctx, zP4, -1, sqlite3_free);
       }else{
 #ifdef SQLITE_ENABLE_EXPLAIN_COMMENTS
-        char *zCom = sqlite3VdbeDisplayComment(pVTab->db, pOp, pCur->zP4);
+        char *zCom = sqlite3VdbeDisplayComment(pVTab->db, pOp, zP4);
         sqlite3_result_text(ctx, zCom, -1, sqlite3_free);
 #endif
+        sqlite3_free(zP4);
       }
       break;
     case 6:     /* p5 */
@@ -293,7 +289,7 @@ static int bytecodevtabColumn(
       if( pCur->iRowid==pCur->iAddr+1 ){
         break;  /* Result is NULL for the main program */
       }else if( aOp[0].p4.z!=0 ){
-         sqlite3_result_text(ctx, aOp[0].p4.z+3, -1, SQLITE_STATIC);
+         sqlite3_result_text(ctx, aOp[0].p4.z+3, -1, SQLITE_TRANSIENT);
       }else{
          sqlite3_result_text(ctx, "(FK)", 4, SQLITE_STATIC);
       }
@@ -315,13 +311,13 @@ static int bytecodevtabColumn(
 #endif
 
     case 20:  /* tables_used.type */
-      sqlite3_result_text(ctx, pCur->zType, -1, SQLITE_STATIC);
+      sqlite3_result_text(ctx, pCur->zType, -1, SQLITE_TRANSIENT);
       break;
     case 21:  /* tables_used.schema */
-      sqlite3_result_text(ctx, pCur->zSchema, -1, SQLITE_STATIC);
+      sqlite3_result_text(ctx, pCur->zSchema, -1, SQLITE_TRANSIENT);
       break;
     case 22:  /* tables_used.name */
-      sqlite3_result_text(ctx, pCur->zName, -1, SQLITE_STATIC);
+      sqlite3_result_text(ctx, pCur->zName, -1, SQLITE_TRANSIENT);
       break;
     case 23:  /* tables_used.wr */
       sqlite3_result_int(ctx, 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3VdbeDisplayComment`
- 外部函数：`sqlite3VdbeDisplayP4`
- 外部函数：`sqlite3VdbeMemRelease`
- 外部函数：`sqlite3VdbeMemSetNull`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_result_int`
- 外部函数：`sqlite3_result_text`
- 大写宏：`NULL`
- 大写宏：`SQLITE_ENABLE_EXPLAIN_COMMENTS`
- 大写宏：`SQLITE_STATIC`
- 外部类型：`Clear`
- 外部类型：`Cursors`
- 外部类型：`Op`
- 外部类型：`Operand`
- 外部类型：`Provide`
- 外部类型：`Rendered`
- 外部类型：`Result`
- 外部类型：`bytecodevtab`
- 外部类型：`bytecodevtab_cursor`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-6227f85b20` → 本草稿移入 `cases/defect/auto-sqlite-6227f85b20/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
