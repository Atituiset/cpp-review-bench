# auto-sqlite-957874899e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b44d57ea37f05198c04fd7edf3cabaebe6cb91b4](https://github.com/sqlite/sqlite/commit/b44d57ea37f05198c04fd7edf3cabaebe6cb91b4) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b44d57ea37f05198c04fd7edf3cabaebe6cb91b4 (https://github.com/sqlite/sqlite/commit/b44d57ea37f05198c04fd7edf3cabaebe6cb91b4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1830；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b44d57ea37f05198c04fd7edf3cabaebe6cb91b4 R-Tree hardening for corrupt schemas: Do not allow the shadow tables of an :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1827,8 +1827,8 @@ static int rtreeColumn(sqlite3_vtab_cursor *cur, sqlite3_context *ctx, int i){
   }else{
     if( !pCsr->bAuxValid ){
       if( pCsr->pReadAux==0 ){
-        rc = sqlite3_prepare_v3(pRtree->db, pRtree->zReadAuxSql, -1, 0,
-                                &pCsr->pReadAux, 0);
+        rc = sqlite3_prepare_v3(pRtree->db, pRtree->zReadAuxSql, -1,
+                                SQLITE_PREPARE_NO_VTAB, &pCsr->pReadAux, 0);
         if( rc ) return rc;
       }
       sqlite3_bind_int64(pCsr->pReadAux, 1, 
@@ -3437,7 +3437,9 @@ static int rtreeQueryStat1(sqlite3 *db, Rtree *pRtree){
   if( zSql==0 ){
     rc = SQLITE_NOMEM;
   }else{
-    rc = sqlite3_prepare_v2(db, zSql, -1, &p, 0);
+    /* The schema might make sqlite_stat1 a view or virtual table, so
+    ** prepare the statement as if it came from the schema */
+    rc = sqlite3_prepare_v3(db, zSql, -1, SQLITE_PREPARE_FROM_DDL, &p, 0);
     if( rc==SQLITE_OK ){
       if( sqlite3_step(p)==SQLITE_ROW ) nRow = sqlite3_column_int64(p, 0);
       rc = sqlite3_finalize(p);
@@ -3632,7 +3634,8 @@ static int getIntFromStmt(sqlite3 *db, const char *zSql, int *piVal){
   int rc = SQLITE_NOMEM;
   if( zSql ){
     sqlite3_stmt *pStmt = 0;
-    rc = sqlite3_prepare_v2(db, zSql, -1, &pStmt, 0);
+    /* The shadow tables must not be virtual tables */
+    rc = sqlite3_prepare_v3(db, zSql, -1, SQLITE_PREPARE_NO_VTAB, &pStmt, 0);
     if( rc==SQLITE_OK ){
       if( SQLITE_ROW==sqlite3_step(pStmt) ){
         *piVal = sqlite3_column_int(pStmt, 0);
@@ -3963,9 +3966,14 @@ static void rtreeCheckReset(RtreeCheck *pCheck, sqlite3_stmt *pStmt){
 **
 ** If successful, a pointer to the new SQL statement is returned. Otherwise,
 ** NULL is returned and an error code left in RtreeCheck.rc.
+**
+** The statement may read virtual tables only if bVtab is true.  Only the
+** statement that reads the rtree table itself sets bVtab.  The shadow
+** tables are never virtual tables.
 */
 static sqlite3_stmt *rtreeCheckPrepare(
   RtreeCheck *pCheck,             /* RtreeCheck object */
+  int bVtab,                      /* True to allow virtual tables */
   const char *zFmt, ...           /* Format string and trailing args */
 ){
   va_list ap;
@@ -3979,7 +3987,9 @@ static sqlite3_stmt *rtreeCheckPrepare(
     if( z==0 ){
       pCheck->rc = SQLITE_NOMEM;
     }else{
-      pCheck->rc = sqlite3_prepare_v2(pCheck->db, z, -1, &pRet, 0);
+      pCheck->rc = sqlite3_prepare_v3(pCheck->db, z, -1,
+          bVtab ? 0 : SQLITE_PREPARE_NO_VTAB, &pRet, 0
+      );
     }
   }
 
@@ -4031,7 +4041,7 @@ static u8 *rtreeCheckGetNode(RtreeCheck *pCheck, i64 iNode, int *pnNode){
   u8 *pRet = 0;                   /* Return value */
 
   if( pCheck->rc==SQLITE_OK && pCheck->pGetNode==0 ){
-    pCheck->pGetNode = rtreeCheckPrepare(pCheck,
+    pCheck->pGetNode = rtreeCheckPrepare(pCheck, 0,
         "SELECT data FROM %Q.'%q_node' WHERE nodeno=?", 
         pCheck->zDb, pCheck->zTab
     );
@@ -4086,7 +4096,7 @@ static void rtreeCheckMapping(
 
   assert( bLeaf==0 || bLeaf==1 );
   if( pCheck->aCheckMapping[bLeaf]==0 ){
-    pCheck->aCheckMapping[bLeaf] = rtreeCheckPrepare(pCheck,
+    pCheck->aCheckMapping[bLeaf] = rtreeCheckPrepare(pCheck, 0,
         azSql[bLeaf], pCheck->zDb, pCheck->zTab
     );
   }
@@ -4235,7 +4245,7 @@ static void rtreeCheckNode(
 static void rtreeCheckCount(RtreeCheck *pCheck, const char *zTbl, i64 nExpect){
   if( pCheck->rc==SQLITE_OK ){
     sqlite3_stmt *pCount;
-    pCount = rtreeCheckPrepare(pCheck, "SELECT count(*) FROM %Q.'%q%s'",
+    pCount = rtreeCheckPrepare(pCheck, 0, "SELECT count(*) FROM %Q.'%q%s'",
         pCheck->zDb, pCheck->zTab, zTbl
     );
     if( pCount ){
@@ -4273,7 +4283,8 @@ static int rtreeCheckTable(
   check.zTab = zTab;
 
   /* Find the number of auxiliary columns */
-  pStmt = rtreeCheckPrepare(&check, "SELECT * FROM %Q.'%q_rowid'", zDb, zTab);
+  pStmt = rtreeCheckPrepare(&check, 0, "SELECT * FROM %Q.'%q_rowid'",
+                            zDb, z
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`count`
- 外部函数：`sqlite3_column_count`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_prepare_v3`
- 外部函数：`sqlite3_step`
- 大写宏：`FROM`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`WHERE`
- 外部类型：`Find`
- 外部类型：`Format`
- 外部类型：`If`
- 外部类型：`Otherwise`
- 外部类型：`Return`
- 外部类型：`RtreeCheck`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-957874899e` → 本草稿移入 `cases/defect/auto-sqlite-957874899e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
