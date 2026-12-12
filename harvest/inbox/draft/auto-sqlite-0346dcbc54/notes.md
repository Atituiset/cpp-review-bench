# auto-sqlite-0346dcbc54

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#6e5523c7d53e76269b6ad902ca817772e4e90e2e](https://github.com/sqlite/sqlite/commit/6e5523c7d53e76269b6ad902ca817772e4e90e2e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #6e5523c7d53e76269b6ad902ca817772e4e90e2e (https://github.com/sqlite/sqlite/commit/6e5523c7d53e76269b6ad902ca817772e4e90e2e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1097；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 6e5523c7d53e76269b6ad902ca817772e4e90e2e Enhance sqlite3VtabBegin() so that it better deals with xBegin methods :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -741,6 +741,11 @@ int sqlite3VtabCallConnect(Parse *pParse, Table *pTab){
 static int growVTrans(sqlite3 *db){
   const int ARRAY_INCR = 5;
 
+  if( sqlite3FaultSim(901) ){  /* Simulate an OOM */
+    sqlite3OomFault(db);
+    return SQLITE_NOMEM_BKPT;
+  }
+
   /* Grow the sqlite3.aVTrans array if required */
   if( (db->nVTrans%ARRAY_INCR)==0 ){
     VTable **aVTrans;
@@ -1087,17 +1092,22 @@ int sqlite3VtabBegin(sqlite3 *db, VTable *pVTab){
     }
 
     /* Invoke the xBegin method. If successful, add the vtab to the
-    ** sqlite3.aVTrans[] array. */
-    rc = growVTrans(db);
+    ** sqlite3.aVTrans[] array.  Grow that array only after xBegin
+    ** returns, since xBegin might run SQL that ends the transaction
+    ** and frees the array. */
+    rc = pModule->xBegin(pVTab->pVtab);
     if( rc==SQLITE_OK ){
-      rc = pModule->xBegin(pVTab->pVtab);
-      if( rc==SQLITE_OK ){
-        int iSvpt = db->nStatement + db->nSavepoint;
-        addToVTrans(db, pVTab);
-        if( iSvpt && pModule->xSavepoint ){
-          pVTab->iSavepoint = iSvpt;
-          rc = pModule->xSavepoint(pVTab->pVtab, iSvpt-1);
-        }
+      int iSvpt;
+      rc = growVTrans(db);
+      if( rc!=SQLITE_OK ){
+        if( pModule->xRollback ) pModule->xRollback(pVTab->pVtab);
+        return rc;
+      }
+      iSvpt = db->nStatement + db->nSavepoint;
+      addToVTrans(db, pVTab);
+      if( iSvpt && pModule->xSavepoint ){
+        pVTab->iSavepoint = iSvpt;
+        rc = pModule->xSavepoint(pVTab->pVtab, iSvpt-1);
       }
     }
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`xBegin`
- 外部函数：`xSavepoint`
- 大写宏：`ARRAY_INCR`
- 大写宏：`SQLITE_OK`
- 外部类型：`Add`
- 外部类型：`Grow`
- 外部类型：`If`
- 外部类型：`Invoke`
- 外部类型：`VTable`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0346dcbc54` → 本草稿移入 `cases/defect/auto-sqlite-0346dcbc54/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
