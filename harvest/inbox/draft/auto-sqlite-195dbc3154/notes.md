# auto-sqlite-195dbc3154

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#42c971b623c1bd16ba035fdcdc7365be92e5784b](https://github.com/sqlite/sqlite/commit/42c971b623c1bd16ba035fdcdc7365be92e5784b) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #42c971b623c1bd16ba035fdcdc7365be92e5784b (https://github.com/sqlite/sqlite/commit/42c971b623c1bd16ba035fdcdc7365be92e5784b)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 42c971b623c1bd16ba035fdcdc7365be92e5784b RETURNING on an INSERT into a virtual table now runs after the xUpdate  :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -9091,7 +9091,8 @@ case OP_VRename: {
 **
 ** P1 is a boolean flag. If it is set to true and the xUpdate call
 ** is successful, then the value returned by sqlite3_last_insert_rowid()
-** is set to the value of the rowid for the row just inserted.
+** is set to the value of the rowid for the row just inserted.  If
+** argv[1] was NULL, then the new rowid is also written into register P3+1.
 **
 ** P5 is the error actions (OE_Replace, OE_Fail, OE_Ignore, etc) to
 ** apply in the case of a constraint failure on an insert or update.
@@ -9136,9 +9137,18 @@ case OP_VUpdate: {
     pVtab->nRef--;
     db->vtabOnConflict = vtabOnConflict;
     sqlite3VtabImportErrmsg(p, pVtab);
+    for(i=0; i<nArg; i++){
+      /* xUpdate might have changed the text encoding of an argument, but
+      ** RETURNING reads these registers afterwards */
+      if( sqlite3VdbeChangeEncoding(apArg[i], encoding) ) goto no_mem;
+    }
     if( rc==SQLITE_OK && pOp->p1 ){
       assert( nArg>1 && apArg[0] && (apArg[0]->flags&MEM_Null) );
       db->lastRowid = rowid;
+      if( apArg[1]->flags & MEM_Null ){
+        /* Store the rowid chosen by xUpdate where RETURNING can see it */
+        sqlite3VdbeMemSetInt64(apArg[1], rowid);
+      }
     }
     if( (rc&0xff)==SQLITE_CONSTRAINT && pOp->p4.pVtab->bConstraint ){
       if( pOp->p5==OE_Ignore ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`actions`
- 外部函数：`assert`
- 外部函数：`sqlite3VtabImportErrmsg`
- 外部函数：`sqlite3_last_insert_rowid`
- 大写宏：`SQLITE_CONSTRAINT`
- 大写宏：`SQLITE_OK`
- 外部类型：`If`
- 外部类型：`MEM_Null`
- 外部类型：`OE_Fail`
- 外部类型：`OE_Ignore`
- 外部类型：`OE_Replace`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-195dbc3154` → 本草稿移入 `cases/defect/auto-sqlite-195dbc3154/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
