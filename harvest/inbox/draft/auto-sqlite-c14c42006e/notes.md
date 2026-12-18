# auto-sqlite-c14c42006e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#52919068c2239b34bb6e9c99218a54671a78cf52](https://github.com/sqlite/sqlite/commit/52919068c2239b34bb6e9c99218a54671a78cf52) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #52919068c2239b34bb6e9c99218a54671a78cf52 (https://github.com/sqlite/sqlite/commit/52919068c2239b34bb6e9c99218a54671a78cf52)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 393；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 52919068c2239b34bb6e9c99218a54671a78cf52 When loading the schema of a read-only db, skip only trigger entries whose SQL begins with CREATE TRIGGER, so that the . :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -132,6 +132,17 @@ int sqlite3InitCallback(void *pInit, int argc, char **argv, char **NotUsed){
     const char *zEnd;
     TESTONLY(int rcp);            /* Return code from sqlite3_prepare() */
 
+    if( sqlite3_stricmp(argv[0],"trigger")==0
+     && sqlite3_strnicmp(argv[4],"CREATE TRIGGER ",15)==0
+     && db->aDb[iDb].pBt!=0
+     && sqlite3BtreeIsReadonly(db->aDb[iDb].pBt)
+    ){
+      /* Triggers never fire on a read-only database, so do not parse them.
+      ** But if the SQL text is something other than CREATE TRIGGER, fall
+      ** through so that the corruption is detected. */
+      return 0;
+    }
+
     assert( db->init.busy );
     db->init.iDb = iDb;
 
@@ -390,9 +401,8 @@ int sqlite3InitOne(sqlite3 *db, int iDb, char **pzErrMsg, u32 mFlags){
   {
     char *zSql;
     zSql = sqlite3MPrintf(db, 
-        "SELECT*FROM\"%w\".%s %sORDER BY rowid",
-        db->aDb[iDb].zDbSName, zSchemaTabName,
-        sqlite3BtreeIsReadonly(db->aDb[iDb].pBt)?"WHERE type<>'trigger'":"");
+        "SELECT*FROM\"%w\".%s ORDER BY rowid",
+        db->aDb[iDb].zDbSName, zSchemaTabName);
 #ifndef SQLITE_OMIT_AUTHORIZATION
     {
       sqlite3_xauth xAuth;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3BtreeIsReadonly`
- 外部函数：`sqlite3MPrintf`
- 外部函数：`sqlite3_prepare`
- 大写宏：`FROM`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_OMIT_AUTHORIZATION`
- 大写宏：`TESTONLY`
- 大写宏：`WHERE`
- 外部类型：`Return`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-c14c42006e` → 本草稿移入 `cases/defect/auto-sqlite-c14c42006e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
