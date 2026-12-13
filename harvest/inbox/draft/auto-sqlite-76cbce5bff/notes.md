# auto-sqlite-76cbce5bff

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ddce6cc07a7ef0e507f6832c4b9611af4f8ff224](https://github.com/sqlite/sqlite/commit/ddce6cc07a7ef0e507f6832c4b9611af4f8ff224) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-13 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ddce6cc07a7ef0e507f6832c4b9611af4f8ff224 (https://github.com/sqlite/sqlite/commit/ddce6cc07a7ef0e507f6832c4b9611af4f8ff224)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ddce6cc07a7ef0e507f6832c4b9611af4f8ff224 Harden processing against abusive recursive invocations of SQL, especially :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -112,6 +112,13 @@ static void attachFunc(
   if( zFile==0 ) zFile = "";
   if( zName==0 ) zName = "";
 
+  /* The statement being prepared might hold pointers into db->aDb[] */
+  if( db->pParse ){
+    zErrDyn = sqlite3MPrintf(db, "cannot ATTACH database while another "
+                                 "statement is being prepared");
+    goto attach_error;
+  }
+
 #ifndef SQLITE_OMIT_DESERIALIZE
 # define REOPEN_AS_MEMDB(db)  (db->init.reopenMemdb)
 #else
@@ -328,6 +335,11 @@ static void detachFunc(
   UNUSED_PARAMETER(NotUsed);
 
   if( zName==0 ) zName = "";
+  if( db->pParse ){
+    sqlite3_snprintf(sizeof(zErr),zErr, "cannot DETACH database while "
+                                        "another statement is being prepared");
+    goto detach_error;
+  }
   for(i=0; i<db->nDb; i++){
     pDb = &db->aDb[i];
     if( pDb->pBt==0 ) continue;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`SQLITE_OMIT_DESERIALIZE`
- 大写宏：`UNUSED_PARAMETER`
- 外部类型：`NotUsed`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-76cbce5bff` → 本草稿移入 `cases/defect/auto-sqlite-76cbce5bff/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
