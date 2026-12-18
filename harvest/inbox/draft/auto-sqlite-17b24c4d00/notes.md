# auto-sqlite-17b24c4d00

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
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 31（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2ac0b13778918b04ea75f04a6e144d83a80ce889 (https://github.com/sqlite/sqlite/commit/2ac0b13778918b04ea75f04a6e144d83a80ce889)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 605；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2ac0b13778918b04ea75f04a6e144d83a80ce889 Merge trunk into the wasm-rework-2026 branch. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -602,7 +602,7 @@ static int dbdataNext(sqlite3_vtab_cursor *pCursor){
         if( pCsr->bOnePage==0 && pCsr->iPgno>pCsr->szDb ) return SQLITE_OK;
         rc = dbdataLoadPage(pCsr, pCsr->iPgno, &pCsr->aPage, &pCsr->nPage);
         if( rc!=SQLITE_OK ) return rc;
-        if( pCsr->aPage && pCsr->nPage>=256 ) break;
+        if( pCsr->aPage && pCsr->nPage>=256 && pCsr->nPage<=65536 ) break;
         sqlite3_free(pCsr->aPage);
         pCsr->aPage = 0;
         if( pCsr->bOnePage ) return SQLITE_OK;
@@ -730,9 +730,13 @@ static int dbdataNext(sqlite3_vtab_cursor *pCursor){
                 int nOvfl = 0;
                 int nCopy;
                 rc = dbdataLoadPage(pCsr, pgnoOvfl, &aOvfl, &nOvfl);
-                assert( rc!=SQLITE_OK || aOvfl==0 || nOvfl==pCsr->nPage );
                 if( rc!=SQLITE_OK ) return rc;
-                if( aOvfl==0 ) break;
+                if( aOvfl==0 || nOvfl<U ){
+                  /* A page returned by a "()" function might be shorter
+                  ** than the b-tree page.  Treat it as missing. */
+                  sqlite3_free(aOvfl);
+                  break;
+                }
 
                 nCopy = U-4;
                 if( nCopy>nRem ) nCopy = nRem;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`of`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_column_blob`
- 外部函数：`sqlite3_column_bytes`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 大写宏：`OUT`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 外部类型：`Cursor`
- 外部类型：`DbdataCursor`
- 外部类型：`Page`
- 外部类型：`Size`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-17b24c4d00` → 本草稿移入 `cases/defect/auto-sqlite-17b24c4d00/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
