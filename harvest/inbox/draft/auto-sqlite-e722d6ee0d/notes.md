# auto-sqlite-e722d6ee0d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b0d4935f64d6d81139b8415e65155ebcdc1b79a0](https://github.com/sqlite/sqlite/commit/b0d4935f64d6d81139b8415e65155ebcdc1b79a0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-26 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 7 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b0d4935f64d6d81139b8415e65155ebcdc1b79a0 (https://github.com/sqlite/sqlite/commit/b0d4935f64d6d81139b8415e65155ebcdc1b79a0)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 8805；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b0d4935f64d6d81139b8415e65155ebcdc1b79a0 Fix "PRAGMA integrity_check" so that in shared-cache mode it always uses the vtab object belonging to the current connec :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -8791,6 +8791,7 @@ case OP_VOpen: {             /* ncycle */
 */
 case OP_VCheck: {             /* out2 */
   Table *pTab;
+  VTable *pVTable;
   sqlite3_vtab *pVtab;
   const sqlite3_module *pModule;
   char *zErr = 0;
@@ -8802,20 +8803,23 @@ case OP_VCheck: {             /* out2 */
   assert( pTab!=0 );
   assert( pTab->nTabRef>0 );
   assert( IsVirtual(pTab) );
-  if( pTab->u.vtab.p==0 ) break;
-  pVtab = pTab->u.vtab.p->pVtab;
+  /* Use the VTable that belongs to this connection. In shared-cache mode
+  ** the pTab->u.vtab.p list may also contain those of other connections. */
+  pVTable = sqlite3GetVTable(db, pTab);
+  if( pVTable==0 ) break;
+  pVtab = pVTable->pVtab;
   assert( pVtab!=0 );
   pModule = pVtab->pModule;
   assert( pModule!=0 );
   assert( pModule->iVersion>=4 );
   assert( pModule->xIntegrity!=0 );
-  sqlite3VtabLock(pTab->u.vtab.p);
+  sqlite3VtabLock(pVTable);
   assert( pOp->p1>=0 && pOp->p1<db->nDb );
   pVtab->nRef++;  /* Do not let xIntegrity drop the table */
   rc = pModule->xIntegrity(pVtab, db->aDb[pOp->p1].zDbSName, pTab->zName,
                            pOp->p3, &zErr);
   pVtab->nRef--;
-  sqlite3VtabUnlock(pTab->u.vtab.p);
+  sqlite3VtabUnlock(pVTable);
   if( rc ){
     sqlite3_free(zErr);
     goto abort_due_to_error;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3VtabLock`
- 外部函数：`sqlite3VtabUnlock`
- 外部函数：`sqlite3_free`
- 外部函数：`xIntegrity`
- 外部类型：`Do`
- 外部类型：`OP_VCheck`
- 外部类型：`Table`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-e722d6ee0d` → 本草稿移入 `cases/defect/auto-sqlite-e722d6ee0d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
