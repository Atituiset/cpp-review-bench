# auto-sqlite-4104e12b82

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#28a118796a131c3444b894b75f9b502ab0a42f65](https://github.com/sqlite/sqlite/commit/28a118796a131c3444b894b75f9b502ab0a42f65) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 38（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #28a118796a131c3444b894b75f9b502ab0a42f65 (https://github.com/sqlite/sqlite/commit/28a118796a131c3444b894b75f9b502ab0a42f65)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 729；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 28a118796a131c3444b894b75f9b502ab0a42f65 sqldiff: output all DROP INDEX statements first, so that the script does not fail when a new index reuses the name of an :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -536,6 +536,29 @@ static void appendIsChanged(
   sqlite3_str_appendf(pStr, ")");
 }
 
+/*
+** Output a DROP INDEX statement for each index on table zTab of the first
+** database that is missing from the second database, or that has a different
+** definition there.
+*/
+static void drop_indexes(const char *zTab, FILE *out){
+  sqlite3_stmt *pStmt;      /* Query to find the indexes */
+  pStmt = db_prepare(
+    "SELECT name FROM main.sqlite_schema"
+    " WHERE type='index' AND tbl_name=%Q COLLATE nocase"
+    "   AND sql IS NOT NULL"
+    "   AND sql NOT IN (SELECT sql FROM aux.sqlite_schema"
+    "                    WHERE type='index' AND tbl_name=%Q COLLATE nocase"
+    "                      AND sql IS NOT NULL)",
+    zTab, zTab);
+  while( SQLITE_ROW==sqlite3_step(pStmt) ){
+    char *z = safeId((const char*)sqlite3_column_text(pStmt,0));
+    sqlite3_fprintf(out, "DROP INDEX %s;\n", z);
+    sqlite3_free(z);
+  }
+  sqlite3_finalize(pStmt);
+}
+
 /*
 ** Compute all differences for a single table, except if the
 ** table name is sqlite_schema, ignore the rootpage column.
@@ -714,22 +737,6 @@ static void diff_one_table(const char *zTab, FILE *out){
     goto end_diff_one_table;
   }
 
-  /* Drop indexes that are missing in the destination */
-  pStmt = db_prepare(
-    "SELECT name FROM main.sqlite_schema"
-    " WHERE type='index' AND tbl_name=%Q COLLATE nocase"
-    "   AND sql IS NOT NULL"
-    "   AND sql NOT IN (SELECT sql FROM aux.sqlite_schema"
-    "                    WHERE type='index' AND tbl_name=%Q COLLATE nocase"
-    "                      AND sql IS NOT NULL)",
-    zTab, zTab);
-  while( SQLITE_ROW==sqlite3_step(pStmt) ){
-    char *z = safeId((const char*)sqlite3_column_text(pStmt,0));
-    sqlite3_fprintf(out, "DROP INDEX %s;\n", z);
-    sqlite3_free(z);
-  }
-  sqlite3_finalize(pStmt);
-
   /* Run the query and output differences */
   if( !g.bSchemaOnly ){
     pStmt = db_prepare("%s", sqlite3_str_value(pSql));
@@ -2110,6 +2117,7 @@ int main(int argc, char **argv){
 #endif
   int useTransaction = 0;
   int neverUseTransaction = 0;
+  int bDropIdx;             /* True to output DROP INDEX statements */
 
   g.zArgv0 = argv[0];
   sqlite3_config(SQLITE_CONFIG_SINGLETHREAD);
@@ -2238,11 +2246,21 @@ int main(int argc, char **argv){
            "WITHOUT ROWID;\n"
     );
   }
+  bDropIdx = xDiff==diff_one_table && g.fDebug==0;
   if( zTab ){
+    if( bDropIdx ) drop_indexes(zTab, out);
     xDiff(zTab, out);
   }else{
-    /* Handle tables one by one */
     pStmt = db_prepare("%s", all_tables_sql() );
+    if( bDropIdx ){
+      /* Drop old indexes from all tables first, because a new index on one
+      ** table might reuse the name of an old index on another table. */
+      while( SQLITE_ROW==sqlite3_step(pStmt) ){
+        drop_indexes((const char*)sqlite3_column_text(pStmt,0), out);
+      }
+      sqlite3_reset(pStmt);
+    }
+    /* Handle tables one by one */
     while( SQLITE_ROW==sqlite3_step(pStmt) ){
       xDiff((const char*)sqlite3_column_text(pStmt,0), out);
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`exit`
- 外部函数：`isalpha`
- 外部函数：`isdigit`
- 外部函数：`module_name`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_create_function`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_exec`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_fprintf`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_keyword_check`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_result_text`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_finish`
- 外部函数：`sqlite3_str_new`
- 外部函数：`sqlite3_str_value`
- 外部函数：`sqlite3_str_vappendf`
- 外部函数：`sqlite3_stricmp`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`tblmap`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`AND`
- 大写宏：`COLLATE`
- 大写宏：`CREATE`
- 大写宏：`DROP`
- 大写宏：`FROM`
- 大写宏：`INDEX`
- 大写宏：`INSERT`
- 大写宏：`INTO`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`SELECT`
- 大写宏：`SQL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`SQLITE_UTF8`
- 大写宏：`TABLE`
- 大写宏：`TEMP`
- 大写宏：`UNION`
- 大写宏：`VALUES`
- 大写宏：`WHERE`
- 外部类型：`Compute`
- 外部类型：`Drop`
- 外部类型：`Run`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-4104e12b82` → 本草稿移入 `cases/defect/auto-sqlite-4104e12b82/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
