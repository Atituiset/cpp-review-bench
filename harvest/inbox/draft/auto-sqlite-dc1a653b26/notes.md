# auto-sqlite-dc1a653b26

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#028c36f0c9d947aae67fe00aa37b7464c6596d7a](https://github.com/sqlite/sqlite/commit/028c36f0c9d947aae67fe00aa37b7464c6596d7a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #028c36f0c9d947aae67fe00aa37b7464c6596d7a (https://github.com/sqlite/sqlite/commit/028c36f0c9d947aae67fe00aa37b7464c6596d7a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 3019；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 028c36f0c9d947aae67fe00aa37b7464c6596d7a Use sqlite3_result_pointer() and sqlite3_value_pointer() to pass cursor pointers to fts5 auxiliary functions. Fix for re :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -182,6 +182,12 @@ struct Fts5Sorter {
 /* Size (int bytes) of an Fts5Sorter object with N indexes */
 #define SZ_FTS5SORTER(N) (offsetof(Fts5Sorter,nIdx)+((N+2)/2)*sizeof(i64))
 
+/*
+** Pointer type used with sqlite3_result_pointer() and sqlite3_value_pointer()
+** to pass FTS5 cursors to auxiliary functions.
+*/
+#define FTS5_CURSOR_PTR "fts5cursor"
+
 /*
 ** Virtual-table cursor object.
 **
@@ -3008,21 +3014,16 @@ static void fts5ApiCallback(
 
   Fts5Auxiliary *pAux;
   Fts5Cursor *pCsr;
-  i64 iCsrId;
 
   assert( argc>=1 );
   pAux = (Fts5Auxiliary*)sqlite3_user_data(context);
-  iCsrId = sqlite3_value_int64(argv[0]);
 
-  pCsr = fts5CursorFromCsrid(pAux->pGlobal, iCsrId);
-  if( pCsr==0 
-   || pCsr->ePlan==0 
-   || pCsr->ePlan==FTS5_PLAN_SPECIAL 
-   || CsrFlagTest(pCsr, FTS5CSR_EOF)
-  ){
-    fts5ResultError(context, "no such cursor: %lld", iCsrId);
+  pCsr = (Fts5Cursor*)sqlite3_value_pointer(argv[0], FTS5_CURSOR_PTR);
+  if( pCsr==0 || pCsr->ePlan==0 || pCsr->ePlan==FTS5_PLAN_SPECIAL ){
+    fts5ResultError(context, "no such cursor");
   }else{
     sqlite3_vtab *pTab = pCsr->base.pVtab;
+    assert( CsrFlagTest(pCsr, FTS5CSR_EOF)==0 );
     fts5ApiInvoke(pAux, pCsr, context, argc-1, &argv[1]);
     sqlite3_free(pTab->zErrMsg);
     pTab->zErrMsg = 0;
@@ -3143,10 +3144,12 @@ static int fts5ColumnMethod(
 
   if( iCol==pConfig->nCol ){
     /* User is requesting the value of the special column with the same name
-    ** as the table. Return the cursor integer id number. This value is only
-    ** useful in that it may be passed as the first argument to an FTS5
-    ** auxiliary function.  */
-    sqlite3_result_int64(pCtx, pCsr->iCsrId);
+    ** as the table. Return a pointer to the cursor, using the pointer-passing
+    ** interface. SQL sees this value as NULL. It is only useful in that it 
+    ** may be passed as the first argument to an FTS5 auxiliary function. A
+    ** pointer is used instead of an integer id so that SQL code cannot forge
+    ** a reference to some other cursor.  */
+    sqlite3_result_pointer(pCtx, (void*)pCsr, FTS5_CURSOR_PTR, 0);
   }else if( iCol==pConfig->nCol+1 ){
     /* The value of the "rank" column. */
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fts5ApiInvoke`
- 外部函数：`object`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_result_error`
- 外部函数：`sqlite3_result_int64`
- 外部函数：`sqlite3_user_data`
- 外部函数：`sqlite3_value_int64`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`xFunc`
- 大写宏：`FTS5`
- 外部类型：`An`
- 外部类型：`Associated`
- 外部类型：`Default`
- 外部类型：`First`
- 外部类型：`Fts5Auxiliary`
- 外部类型：`Fts5Context`
- 外部类型：`Fts5Cursor`
- 外部类型：`Fts5Global`
- 外部类型：`Fts5Sorter`
- 外部类型：`Fts5TokenizerModule`
- 外部类型：`Return`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Used`
- 外部类型：`User`
- 外部类型：`Virtual`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-dc1a653b26` → 本草稿移入 `cases/defect/auto-sqlite-dc1a653b26/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
