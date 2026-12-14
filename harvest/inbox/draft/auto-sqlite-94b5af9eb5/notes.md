# auto-sqlite-94b5af9eb5

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#2c52abc684c3131346f8ec15bfff7c44deacecf1](https://github.com/sqlite/sqlite/commit/2c52abc684c3131346f8ec15bfff7c44deacecf1) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 18（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2c52abc684c3131346f8ec15bfff7c44deacecf1 (https://github.com/sqlite/sqlite/commit/2c52abc684c3131346f8ec15bfff7c44deacecf1)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 956；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2c52abc684c3131346f8ec15bfff7c44deacecf1 Further hardening against recursion misuse. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -952,10 +952,12 @@ int sqlite3VtabCallDestroy(sqlite3 *db, int iDb, const char *zTab){
   int rc = SQLITE_OK;
   Table *pTab;
 
+  /* The table might already be gone if SQL run by a virtual table
+  ** method dropped it while this DROP TABLE was running. */
   pTab = sqlite3FindTable(db, zTab, db->aDb[iDb].zDbSName);
-  if( ALWAYS(pTab!=0)
-   && ALWAYS(IsVirtual(pTab))
-   && ALWAYS(pTab->u.vtab.p!=0)
+  if( pTab!=0
+   && IsVirtual(pTab)
+   && pTab->u.vtab.p!=0
   ){
     VTable *p;
     int (*xDestroy)(sqlite3_vtab *);
@@ -970,7 +972,13 @@ int sqlite3VtabCallDestroy(sqlite3 *db, int iDb, const char *zTab){
     if( xDestroy==0 ) xDestroy = p->pMod->pModule->xDisconnect;
     assert( xDestroy!=0 );
     pTab->nTabRef++;
+    /* Hold a reference so that a recursive DROP TABLE of the same table
+    ** from within xDestroy fails with SQLITE_LOCKED.  On success, the
+    ** xDestroy method frees the sqlite3_vtab, so the reference is only
+    ** released if xDestroy fails. */
+    p->pVtab->nRef++;
     rc = xDestroy(p->pVtab);
+    if( rc!=SQLITE_OK ) p->pVtab->nRef--;
     /* Remove the sqlite3_vtab* from the aVTrans[] array, if applicable */
     if( rc==SQLITE_OK ){
       assert( pTab->u.vtab.p==p && p->pNext==0 );
@@ -1109,7 +1117,9 @@ int sqlite3VtabBegin(sqlite3 *db, VTable *pVTab){
       addToVTrans(db, pVTab);
       if( iSvpt && pModule->xSavepoint ){
         pVTab->iSavepoint = iSvpt;
+        pVTab->pVtab->nRef++;  /* Do not let xSavepoint drop the table */
         rc = pModule->xSavepoint(pVTab->pVtab, iSvpt-1);
+        pVTab->pVtab->nRef--;
       }
     }
   }
@@ -1159,7 +1169,9 @@ int sqlite3VtabSavepoint(sqlite3 *db, int op, int iSavepoint){
         if( xMethod && pVTab->iSavepoint>iSavepoint ){
           u64 savedFlags = (db->flags & SQLITE_Defensive);
           db->flags &= ~(u64)SQLITE_Defensive;
+          pVTab->pVtab->nRef++;  /* Do not let xMethod drop the table */
           rc = xMethod(pVTab->pVtab, iSavepoint);
+          pVTab->pVtab->nRef--;
           db->flags |= savedFlags;
         }
         sqlite3VtabUnlock(pVTab);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`int`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3FindTable`
- 外部函数：`xDestroy`
- 外部函数：`xDisconnect`
- 外部函数：`xMethod`
- 外部函数：`xSavepoint`
- 大写宏：`ALWAYS`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_STATE_OPEN`
- 大写宏：`SQLITE_STATE_ZOMBIE`
- 外部类型：`Add`
- 外部类型：`Module`
- 外部类型：`Remove`
- 外部类型：`SQLITE_Defensive`
- 外部类型：`Table`
- 外部类型：`VTable`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-94b5af9eb5` → 本草稿移入 `cases/defect/auto-sqlite-94b5af9eb5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
