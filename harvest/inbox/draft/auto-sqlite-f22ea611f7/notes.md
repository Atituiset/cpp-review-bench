# auto-sqlite-f22ea611f7

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3](https://github.com/sqlite/sqlite/commit/66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3 (https://github.com/sqlite/sqlite/commit/66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 11（原始 PR diff 行 1320；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 66d1cb3e7ccfa58e14614b453d0c80c3d86a3ec3 If the authorizer returns SQLITE_IGNORE for SQLITE_CREATE_VTABLE, make the  :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1305,6 +1305,9 @@ static void sqlite3ForceNotReadOnly(Parse *pParse){
 ** when the "TEMP" or "TEMPORARY" keyword occurs in between
 ** CREATE and TABLE.
 **
+** pModule is the name of the module for a CREATE VIRTUAL TABLE statement,
+** or NULL for any other kind of table.
+**
 ** The new table record is initialized and put in pParse->pNewTable.
 ** As more of the CREATE TABLE statement is parsed, additional action
 ** routines will be called to add more information to this record.
@@ -1317,9 +1320,10 @@ void sqlite3StartTable(
   Token *pName2,   /* Second part of the name of the table or view */
   int isTemp,      /* True if this is a TEMP table */
   int isView,      /* True if this is a VIEW */
-  int isVirtual,   /* True if this is a VIRTUAL table */
+  Token *pModule,  /* Module name if this is a VIRTUAL table, or NULL */
   int noErr        /* Do nothing if table already exists */
 ){
+  int isVirtual = pModule!=0;  /* True if this is a VIRTUAL table */
   Table *pTable;
   char *zName = 0; /* The name of the new table */
   sqlite3 *db = pParse->db;
@@ -1372,7 +1376,13 @@ void sqlite3StartTable(
     if( sqlite3AuthCheck(pParse, SQLITE_INSERT, SCHEMA_TABLE(isTemp), 0, zDb) ){
       goto begin_table_error;
     }
-    if( !isVirtual && sqlite3AuthCheck(pParse, (int)aCode[isTemp+2*isView],
+    if( isVirtual ){
+      /* A virtual table also needs permission for its module */
+      char *zMod = sqlite3NameFromToken(db, pModule);
+      int rc = sqlite3AuthCheck(pParse, SQLITE_CREATE_VTABLE, zName, zMod, zDb);
+      sqlite3DbFree(db, zMod);
+      if( rc ) goto begin_table_error;
+    }else if( sqlite3AuthCheck(pParse, (int)aCode[isTemp+2*isView],
                                        zName, 0, zDb) ){
       goto begin_table_error;
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3AuthCheck`
- 大写宏：`CREATE`
- 大写宏：`SCHEMA_TABLE`
- 大写宏：`SQLITE_INSERT`
- 大写宏：`TABLE`
- 大写宏：`TEMP`
- 大写宏：`TEMPORARY`
- 大写宏：`VIEW`
- 大写宏：`VIRTUAL`
- 外部类型：`As`
- 外部类型：`Do`
- 外部类型：`Second`
- 外部类型：`Table`
- 外部类型：`The`
- 外部类型：`Token`
- 外部类型：`True`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-f22ea611f7` → 本草稿移入 `cases/defect/auto-sqlite-f22ea611f7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
