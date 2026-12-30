# auto-sqlite-cff66de690

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f3e71ef8f94d20e2f9165594e7205184c5b43abf](https://github.com/sqlite/sqlite/commit/f3e71ef8f94d20e2f9165594e7205184c5b43abf) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 41 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f3e71ef8f94d20e2f9165594e7205184c5b43abf (https://github.com/sqlite/sqlite/commit/f3e71ef8f94d20e2f9165594e7205184c5b43abf)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f3e71ef8f94d20e2f9165594e7205184c5b43abf RBU: when resuming an RBU vacuum of a WITHOUT ROWID table, use the collations of the PRIMARY KEY, not the default collat :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1625,6 +1625,9 @@ static sqlite3_stmt *rbuWithoutRowidPKInfo(sqlite3rbu *p, RbuObjIter *pIter){
 ** in order, for the current table. Before each column name, add the text
 ** zPre. After each column name, add the zPost text. Use zSeparator as
 ** the separator text (usually ", ").
+**
+** For a WITHOUT ROWID table, each column name is followed by a COLLATE
+** clause that specifies the collation used by the PRIMARY KEY.
 */
 static char *rbuObjIterGetPkList(
   sqlite3rbu *p,                  /* RBU object */
@@ -1636,6 +1639,21 @@ static char *rbuObjIterGetPkList(
   int iPk = 1;
   char *zRet = 0;
   const char *zSep = "";
+  if( pIter->eType==RBU_PK_WITHOUT_ROWID ){
+    sqlite3_stmt *pXInfo = rbuWithoutRowidPKInfo(p, pIter);
+    while( p->rc==SQLITE_OK && SQLITE_ROW==sqlite3_step(pXInfo) ){
+      if( sqlite3_column_int(pXInfo, 5) ){
+        const char *zCol = (const char*)sqlite3_column_text(pXInfo, 2);
+        const char *zCollate = (const char*)sqlite3_column_text(pXInfo, 4);
+        zRet = rbuMPrintf(p, "%z%s%s\"%w\" COLLATE %Q%s",
+            zRet, zSep, zPre, zCol, zCollate, zPost
+        );
+        zSep = zSeparator;
+      }
+    }
+    rbuFinalize(p, pXInfo);
+    return zRet;
+  }
   while( 1 ){
     int i;
     for(i=0; i<pIter->nTblCol; i++){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`db`
- 外部函数：`int`
- 外部函数：`rbuObjIterGetPkList`
- 外部函数：`rbuSetupCheckpoint`
- 外部函数：`rbu_step`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`stage`
- 外部函数：`state`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`NULL`
- 大写宏：`RBU`
- 大写宏：`RBU_STAGE_CKPT`
- 大写宏：`RBU_STATE_STAGE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`VFS`
- 外部类型：`After`
- 外部类型：`Allocated`
- 外部类型：`Before`
- 外部类型：`Current`
- 外部类型：`Db`
- 外部类型：`Entries`
- 外部类型：`Error`
- 外部类型：`Fd`
- 外部类型：`File`
- 外部类型：`Iterator`
- 外部类型：`Largest`
- 外部类型：`Name`
- 外部类型：`Number`
- 外部类型：`Object`
- 外部类型：`Pages`
- 外部类型：`Path`
- 外部类型：`RbuFrame`
- 外部类型：`RbuObjIter`
- 外部类型：`Rows`
- 外部类型：`See`
- 外部类型：`Separator`
- 外部类型：`The`
- 外部类型：`Total`
- 外部类型：`Use`
- 外部类型：`Used`
- 外部类型：`Value`
- 外部类型：`rbu_file`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-cff66de690` → 本草稿移入 `cases/defect/auto-sqlite-cff66de690/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
