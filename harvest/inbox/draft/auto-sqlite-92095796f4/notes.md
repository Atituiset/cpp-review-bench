# auto-sqlite-92095796f4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e82aba8598536936931c6072ea692ab6db28b133](https://github.com/sqlite/sqlite/commit/e82aba8598536936931c6072ea692ab6db28b133) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 22 |
| 编译错误数（gcc syntax-only） | 16（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e82aba8598536936931c6072ea692ab6db28b133 (https://github.com/sqlite/sqlite/commit/e82aba8598536936931c6072ea692ab6db28b133)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 178；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e82aba8598536936931c6072ea692ab6db28b133 Refactor the expire-on-bind mechanism so that it is less likely to trigger :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -154,12 +154,13 @@ int sqlite3_reset(sqlite3_stmt *pStmt){
 
 /*
 ** Set all the parameters in the compiled SQL statement to NULL.
+**
+** If any parameter has VAR_REPREP_ANY, then expire the statement as well.
 */
 int sqlite3_clear_bindings(sqlite3_stmt *pStmt){
   int i;
   int rc = SQLITE_OK;
   Vdbe *p = (Vdbe*)pStmt;
-  u32 maskSmallInt = 0;  /* Bitmask of bindings with value 0 or 1 */
 #if SQLITE_THREADSAFE
   sqlite3_mutex *mutex;
 #endif
@@ -175,16 +176,11 @@ int sqlite3_clear_bindings(sqlite3_stmt *pStmt){
   sqlite3_mutex_enter(mutex);
   for(i=0; i<p->nVar; i++){
     Mem *pVar = &p->aVar[i];
-    if( (pVar->flags & MEM_Int)!=0 && pVar->u.i>=0 && pVar->u.i<=1 ){
-      maskSmallInt |= i>=31 ? 0x80000000 : ((u32)1)<<i;
-    }
+    assert( (p->prepFlags & SQLITE_PREPARE_SAVESQL)!=0 || pVar->uTemp==0 );
+    if( pVar->uTemp & VAR_REPREP_ANY ) p->expired = 1;
     sqlite3VdbeMemRelease(pVar);
     pVar->flags = MEM_Null;
   }
-  assert( (p->prepFlags & SQLITE_PREPARE_SAVESQL)!=0 || p->expmask==0 );
-  if( (p->expmask&~p->smimask)!=0 || (p->smimask&maskSmallInt)!=0 ){
-    p->expired = 1;
-  }
   sqlite3_mutex_leave(mutex);
   return rc;
 }
@@ -1749,24 +1745,20 @@ static int vdbeUnbind(Vdbe *p, unsigned int i){
 
   pVar = &p->aVar[i];
 
-  /* If the bit corresponding to this variable in Vdbe.expmask is set, then
-  ** binding a new value to this variable invalidates the current query plan.
+  /* If the uTemp field of this variable is not zero, then binding a new
+  ** value to it might invalidate the current query plan.
   **
   ** IMPLEMENTATION-OF: R-57496-20354 If the specific value bound to a host
   ** parameter in the WHERE clause might influence the choice of query plan
   ** for a statement, then the statement will be automatically recompiled,
   ** as if there had been a schema change, on the first sqlite3_step() call
   ** following any change to the bindings of that parameter.
   */
-  assert( (p->prepFlags & SQLITE_PREPARE_SAVESQL)!=0 || p->expmask==0 );
-  assert( (p->expmask & p->smimask)==p->smimask );
-  if( p->expmask!=0 && (p->expmask & (i>=31 ? 0x80000000 : (u32)1<<i))!=0 ){
-    /* If the p->smimask bit is also set, then only expire the statement if
-    ** the value being clobbered was integer value 0 or 1. */
-    if( (p->smimask==0) 
-     || (p->smimask & (i>=31 ? 0x80000000 : (u32)1<<i))==0 
-     || ((pVar->flags & MEM_Int)!=0 && pVar->u.i>=0 && pVar->u.i<=1)
-    ){
+  assert( (p->prepFlags & SQLITE_PREPARE_SAVESQL)!=0 || pVar->uTemp==0 );
+  if( pVar->uTemp ){
+    /* The new value is not an integer, so with VAR_REPREP_SMALL, expire
+    ** only if the statement was prepared with integer 0 or 1. */
+    if( pVar->uTemp & (VAR_REPREP_ANY|VAR_REPREP_WAS01) ){
       p->expired = 1;
     }
   }
@@ -1891,20 +1883,17 @@ int sqlite3_bind_int64(sqlite3_stmt *pStmt, int i, sqlite_int64 iValue){
     return SQLITE_RANGE;
   }
   pVar = &p->aVar[i];
-  if( p->expmask!=0 ){
-    u32 expireMask = i>=32 ? 0x80000000 : (u32)1 << i;
-    assert( (p->expmask & p->smimask)==p->smimask );
-    if( (p->expmask & expireMask)!=0 ){
-      if( (p->smimask & expireMask)!=0 ){
-        /* If the smimask bit is set, only expire the prepared statement
-        ** if the value is changing to or from (0,1) and something else */
-        int sm1 = (pVar->flags & MEM_Int)!=0 && pVar->u.i>=0 && pVar->u.i<=1;
-        int sm2 = iValue>=0 && iValue<=1;
-        if( sm1!=sm2 ){
-          p->expired = 1;
-        }
-      }else if( (pVar->flags & MEM_Int)==0 || iValue!=pVar->u.i ){
-        /* Always expire if the smimask bit is clear */
+  assert( (p->prepFlags & SQLITE_PREPARE_SAVESQL)!=0 || pVar->uTemp==0 );
+  if( pVar->uTemp ){
+    if( pVar->uTemp & VAR_REPREP_ANY ){
+      if( (pVar->flags & MEM_Int)==0 || iValue!=pVar->u.i ){
+        p->expired = 1;
+      }
+    }else{
+      /* With VAR_REPREP_SMALL, expire only if the new value is integer 0
+      ** or 1 and the value at prepare time was not, or the reverse. 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`from`
- 外部函数：`sqlite3VdbeMemMove`
- 外部函数：`sqlite3VdbeMemRelease`
- 外部函数：`sqlite3_mutex_enter`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqlite3_step`
- 大写宏：`IMPLEMENTATION`
- 大写宏：`NULL`
- 大写宏：`SQL`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PREPARE_SAVESQL`
- 大写宏：`SQLITE_RANGE`
- 大写宏：`SQLITE_THREADSAFE`
- 大写宏：`WHERE`
- 外部类型：`Always`
- 外部类型：`Bitmask`
- 外部类型：`If`
- 外部类型：`MEM_Int`
- 外部类型：`MEM_Null`
- 外部类型：`Mem`
- 外部类型：`Set`
- 外部类型：`Vdbe`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-92095796f4` → 本草稿移入 `cases/defect/auto-sqlite-92095796f4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
