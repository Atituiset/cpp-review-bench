# auto-sqlite-5ed93d86a2

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#96a02d7f7f8a2512624907ac77b45ebe0a3aa365](https://github.com/sqlite/sqlite/commit/96a02d7f7f8a2512624907ac77b45ebe0a3aa365) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 79 |
| 编译错误数（gcc syntax-only） | 58（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #96a02d7f7f8a2512624907ac77b45ebe0a3aa365 (https://github.com/sqlite/sqlite/commit/96a02d7f7f8a2512624907ac77b45ebe0a3aa365)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 668；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 96a02d7f7f8a2512624907ac77b45ebe0a3aa365 Merge the latest trunk changes into the branch dealing with the rsync :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -406,6 +406,51 @@ static void printQuoted(FILE *out, sqlite3_value *X){
   }
 }
 
+/*
+** Output SQL that gives table zTab the same AUTOINCREMENT counter that it
+** has in the second database.  The counter is the sqlite_sequence entry with
+** the name of the table.  The rowid of that entry does not matter.
+**
+** If bNew is true, then the output so far creates zTab from scratch.
+** Otherwise zTab is an existing table of the first database, and there is
+** no output if the counter is already correct.
+*/
+static void diff_sequence(const char *zTab, int bNew, FILE *out){
+  sqlite3_stmt *pStmt;      /* Query to find the new counter */
+
+  if( sqlite3_table_column_metadata(g.db,"aux","sqlite_sequence",
+                                    0,0,0,0,0,0) ) return;
+  if( bNew ){
+    pStmt = db_prepare(
+      "SELECT name, seq FROM aux.sqlite_sequence"
+      " WHERE name=%Q COLLATE nocase AND seq IS NOT NULL", zTab);
+  }else{
+    if( sqlite3_table_column_metadata(g.db,"main","sqlite_sequence",
+                                      0,0,0,0,0,0) ) return;
+    pStmt = db_prepare(
+      "SELECT T.name, (SELECT seq FROM aux.sqlite_sequence"
+      "                 WHERE name=%Q COLLATE nocase) AS newseq"
+      "  FROM main.sqlite_schema T"
+      " WHERE T.type='table' AND T.name=%Q COLLATE nocase"
+      "   AND newseq IS NOT (SELECT seq FROM main.sqlite_sequence"
+      "                       WHERE name=%Q COLLATE nocase)",
+      zTab, zTab, zTab);
+  }
+  if( SQLITE_ROW==sqlite3_step(pStmt) ){
+    sqlite3_fprintf(out, "DELETE FROM sqlite_sequence WHERE name=");
+    printQuoted(out, sqlite3_column_value(pStmt,0));
+    sqlite3_fprintf(out, ";\n");
+    if( sqlite3_column_type(pStmt,1)!=SQLITE_NULL ){
+      sqlite3_fprintf(out, "INSERT INTO sqlite_sequence(name,seq) VALUES(");
+      printQuoted(out, sqlite3_column_value(pStmt,0));
+      sqlite3_fprintf(out, ",");
+      printQuoted(out, sqlite3_column_value(pStmt,1));
+      sqlite3_fprintf(out, ");\n");
+    }
+  }
+  sqlite3_finalize(pStmt);
+}
+
 /*
 ** Output SQL that will recreate the aux.zTab table.
 */
@@ -468,6 +513,7 @@ static void dump_table(const char *zTab, FILE *out){
     }
     sqlite3_finalize(pStmt);
     strFree(pIns);
+    diff_sequence(zTab, 1, out);
   } /* endif !g.bSchemaOnly */
   pStmt = db_prepare("SELECT shell_complete_sql(sql) FROM aux.sqlite_schema"
                      " WHERE type='index' AND tbl_name=%Q COLLATE nocase"
@@ -481,6 +527,84 @@ static void dump_table(const char *zTab, FILE *out){
 }
 
 
+/*
+** Return true if column zCol of table zId has the same declared type in
+** both databases.  Both names must already be escaped using safeId().
+*/
+static int sameDeclType(const char *zId, const char *zCol){
+  sqlite3_stmt *pStmt;
+  const char *z1, *z2;
+  int res;
+  pStmt = db_prepare("SELECT A.%s, B.%s FROM main.%s A, aux.%s B",
+                     zCol, zCol, zId, zId);
+  z1 = sqlite3_column_decltype(pStmt, 0);
+  z2 = sqlite3_column_decltype(pStmt, 1);
+  res = sqlite3_stricmp(z1 ? z1 : "", z2 ? z2 : "")==0;
+  sqlite3_finalize(pStmt);
+  return res;
+}
+
+/*
+** Append to pStr an SQL expression that is true if key column zCol of table
+** zId has the same value in both table A and table B.  Values are the same
+** only if they have the same type and the same content, regardless of the
+** collating sequence of the column.
+**
+** The type is ignored if the declared type of the column is not the same in
+** both databases.  In that case the column affinity of the first database
+** might undo any change of type, so that the difference never goes away.
+**
+** The plain "=" term is redundant, but it allows the key index to be used.
+*/
+static void appendSameKey(sqlite3_str *pStr, const char *zId, const char *zCol){
+  sqlite3_str_appendf(pStr, "A.%s=B.%s AND A.%s=B.%s COLLATE BINARY",
+                      zCol, zCol, zCol, zCol);
+  if( sameDeclType(zId, zCol) ){
+    sqlite3_str_appendf(pStr, " AND typeof(A.%s)=type
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`exit`
- 外部函数：`isalpha`
- 外部函数：`isdigit`
- 外部函数：`shell_complete_sql`
- 外部函数：`size`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_text`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_fprintf`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_keyword_check`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_finish`
- 外部函数：`sqlite3_str_new`
- 外部函数：`sqlite3_str_value`
- 外部函数：`sqlite3_str_vappendf`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`AND`
- 大写宏：`COLLATE`
- 大写宏：`DROP`
- 大写宏：`EXISTS`
- 大写宏：`FROM`
- 大写宏：`INDEX`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`ORDER`
- 大写宏：`SELECT`
- 大写宏：`SET`
- 大写宏：`SQL`
- 大写宏：`SQLITE_ROW`
- 大写宏：`WHERE`
- 外部类型：`Array`
- 外部类型：`Change`
- 外部类型：`Compute`
- 外部类型：`Create`
- 外部类型：`Drop`
- 外部类型：`First`
- 外部类型：`Format`
- 外部类型：`Output`
- 外部类型：`Run`
- 外部类型：`Separator`
- 外部类型：`String`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5ed93d86a2` → 本草稿移入 `cases/defect/auto-sqlite-5ed93d86a2/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
