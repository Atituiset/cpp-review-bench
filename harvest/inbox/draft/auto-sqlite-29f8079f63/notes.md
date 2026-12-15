# auto-sqlite-29f8079f63

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78](https://github.com/sqlite/sqlite/commit/ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 25（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78 (https://github.com/sqlite/sqlite/commit/ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 1498；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ef6e3bae4ef5aa837eb6a0eee60c2a570c1bfe78 Fix some problems with defenses against recursively defined fts5 external content tables. Report [bugs:/info/2026-12-15T :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -648,6 +648,21 @@ static int fts5BestIndexMethod(sqlite3_vtab *pVTab, sqlite3_index_info *pInfo){
     return SQLITE_ERROR;
   }
 
+  /* If this is an external content table, prepare the content statement now,
+  ** if it is not already prepared. This ensures that recursively defined
+  ** content tables are detected here, before any statement is cached.  */
+  if( pConfig->eContent==FTS5_CONTENT_EXTERNAL ){
+    Fts5Storage *pStorage = ((Fts5FullTable*)pTab)->pStorage;
+    char **pzSaved = pConfig->pzErrmsg;
+    sqlite3_stmt *pStmt = 0;
+    int rc;
+    pConfig->pzErrmsg = &pTab->base.zErrMsg;
+    rc = sqlite3Fts5StorageStmt(pStorage, FTS5_STMT_LOOKUP, &pStmt, 0);
+    pConfig->pzErrmsg = pzSaved;
+    if( rc!=SQLITE_OK ) return rc;
+    sqlite3Fts5StorageStmtRelease(pStorage, FTS5_STMT_LOOKUP, pStmt);
+  }
+
   idxStr = (char*)sqlite3_malloc64((i64)pInfo->nConstraint * 8 + 1);
   if( idxStr==0 ) return SQLITE_NOMEM;
   pInfo->idxStr = idxStr;
@@ -1495,7 +1510,12 @@ static int fts5FilterMethod(
   int iIdxStr = 0;
   Fts5Expr *pExpr = 0;
 
-  assert( pConfig->bLock==0 );
+  if( pConfig->bLock ){
+    pTab->p.base.zErrMsg = sqlite3_mprintf(
+        "recursively defined fts5 content table"
+    );
+    return SQLITE_ERROR;
+  }
   rc = fts5CheckTokenizeError(pTab);
   if( rc!=SQLITE_OK ) return rc;
   if( pCsr->ePlan ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 外部类型：`Fts5Expr`
- 外部类型：`Fts5FullTable`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-29f8079f63` → 本草稿移入 `cases/defect/auto-sqlite-29f8079f63/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
