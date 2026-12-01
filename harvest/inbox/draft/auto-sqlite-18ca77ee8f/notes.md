# auto-sqlite-18ca77ee8f

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#01c844d7bc43c13023931682374fe2f0ecdef2b4](https://github.com/sqlite/sqlite/commit/01c844d7bc43c13023931682374fe2f0ecdef2b4) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 19 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #01c844d7bc43c13023931682374fe2f0ecdef2b4 (https://github.com/sqlite/sqlite/commit/01c844d7bc43c13023931682374fe2f0ecdef2b4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 01c844d7bc43c13023931682374fe2f0ecdef2b4 Do not allow DDL statements while a prepare is in process, for example via :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4426,6 +4426,9 @@ case OP_ReadCookie: {               /* out2 */
 case OP_SetCookie: {
   Db *pDb;
 
+  if( pOp->p2==BTREE_SCHEMA_VERSION && db->pParse ){
+    goto abort_due_to_schema_busy;
+  }
   sqlite3VdbeIncrWriteCounter(p, 0);
   assert( pOp->p2<SQLITE_N_BTREE_META );
   assert( pOp->p1>=0 && pOp->p1<db->nDb );
@@ -7180,6 +7183,7 @@ case OP_Destroy: {     /* out2 */
   int iMoved;
   int iDb;
 
+  if( db->pParse ) goto abort_due_to_schema_busy;
   sqlite3VdbeIncrWriteCounter(p, 0);
   assert( p->readOnly==0 );
   assert( pOp->p1>1 );
@@ -7413,6 +7417,9 @@ case OP_ParseSchema: {
   char *zSql;
   InitData initData;
 
+  /* OP_SetCookie runs first and checks for a pending prepare */
+  if( NEVER(db->pParse) ) goto abort_due_to_schema_busy;
+
   /* Any prepared statement that invokes this opcode will hold mutexes
   ** on every btree.  This is a prerequisite for invoking
   ** sqlite3InitCallback().
@@ -7494,6 +7501,7 @@ case OP_ParseSchema: {
 */
 case OP_LoadAnalysis: {
   assert( pOp->p1>=0 && pOp->p1<db->nDb );
+  if( db->pParse ) goto abort_due_to_schema_busy;
   rc = sqlite3AnalysisLoad(db, pOp->p1);
   if( rc ) goto abort_due_to_error;
   break; 
@@ -7509,6 +7517,7 @@ case OP_LoadAnalysis: {
 ** schema consistent with what is on disk.
 */
 case OP_DropTable: {
+  if( db->pParse ) goto abort_due_to_schema_busy;
   sqlite3VdbeIncrWriteCounter(p, 0);
   sqlite3UnlinkAndDeleteTable(db, pOp->p1, pOp->p4.z);
   break;
@@ -7523,6 +7532,8 @@ case OP_DropTable: {
 ** schema consistent with what is on disk.
 */
 case OP_DropIndex: {
+  /* OP_Destroy runs first and checks for a pending prepare */
+  if( NEVER(db->pParse) ) goto abort_due_to_schema_busy;
   sqlite3VdbeIncrWriteCounter(p, 0);
   sqlite3UnlinkAndDeleteIndex(db, pOp->p1, pOp->p4.z);
   break;
@@ -7537,6 +7548,8 @@ case OP_DropIndex: {
 ** schema consistent with what is on disk.
 */
 case OP_DropTrigger: {
+  /* OP_SetCookie runs first and checks for a pending prepare */
+  if( NEVER(db->pParse) ) goto abort_due_to_schema_busy;
   sqlite3VdbeIncrWriteCounter(p, 0);
   sqlite3UnlinkAndDeleteTrigger(db, pOp->p1, pOp->p4.z);
   break;
@@ -8641,6 +8654,7 @@ case OP_VCreate: {
 ** of that table.
 */
 case OP_VDestroy: {
+  if( db->pParse ) goto abort_due_to_schema_busy;
   db->nVDestroy++;
   rc = sqlite3VtabCallDestroy(db, pOp->p1, pOp->p4.z);
   db->nVDestroy--;
@@ -9705,4 +9719,15 @@ default: {          /* This is really OP_Noop, OP_Explain */
 abort_due_to_expired:
   rc = SQLITE_SCHEMA;
   goto abort_due_to_error;
+
+  /* Jump to here if this statement tries to change the in-memory schema
+  ** while some other statement is being prepared, for example from within
+  ** a virtual table xBestIndex method.  The statement being prepared might
+  ** hold pointers to the schema objects that would be changed.
+  */
+abort_due_to_schema_busy:
+  sqlite3VdbeError(p,
+     "cannot change the schema while another statement is being prepared");
+  rc = SQLITE_ERROR;
+  goto abort_due_to_error;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3AnalysisLoad`
- 外部函数：`sqlite3InitCallback`
- 外部函数：`sqlite3UnlinkAndDeleteIndex`
- 外部函数：`sqlite3UnlinkAndDeleteTable`
- 外部函数：`sqlite3UnlinkAndDeleteTrigger`
- 外部函数：`sqlite3VdbeIncrWriteCounter`
- 外部函数：`sqlite3VtabCallDestroy`
- 大写宏：`SQLITE_N_BTREE_META`
- 大写宏：`SQLITE_SCHEMA`
- 外部类型：`Any`
- 外部类型：`Db`
- 外部类型：`InitData`
- 外部类型：`OP_DropIndex`
- 外部类型：`OP_DropTable`
- 外部类型：`OP_DropTrigger`
- 外部类型：`OP_LoadAnalysis`
- 外部类型：`OP_SetCookie`
- 外部类型：`OP_VDestroy`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-18ca77ee8f` → 本草稿移入 `cases/defect/auto-sqlite-18ca77ee8f/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
