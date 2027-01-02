# auto-sqlite-1ffddb0d10

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#703c820a7b887a1adf2a224b8475cab5400576ec](https://github.com/sqlite/sqlite/commit/703c820a7b887a1adf2a224b8475cab5400576ec) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2027-01-02 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 25 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #703c820a7b887a1adf2a224b8475cab5400576ec (https://github.com/sqlite/sqlite/commit/703c820a7b887a1adf2a224b8475cab5400576ec)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 703c820a7b887a1adf2a224b8475cab5400576ec In sqlite3_close(), disconnect virtual tables twice.  On the second pass, :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1306,7 +1306,11 @@ static int sqlite3Close(sqlite3 *db, int forceZombie){
     db->trace.xV2(SQLITE_TRACE_CLOSE, db->pTraceArg, db, 0);
   }
 
-  /* Force xDisconnect calls on all virtual tables */
+  /* Force xDisconnect calls on all virtual tables.  SQL run by the
+  ** xDisconnect methods might reconnect some virtual tables, so do it
+  ** a second time, this time with reconnection disabled. */
+  disconnectAllVtab(db);
+  db->mDbFlags |= DBFLAG_Closing;
   disconnectAllVtab(db);
 
   /* If a transaction is open, the disconnectAllVtab() call above
@@ -1322,6 +1326,7 @@ static int sqlite3Close(sqlite3 *db, int forceZombie){
   ** SQLITE_BUSY if the connection can not be closed immediately.
   */
   if( !forceZombie && connectionIsBusy(db) ){
+    db->mDbFlags &= ~DBFLAG_Closing;
     sqlite3ErrorWithMsg(db, SQLITE_BUSY, "unable to close due to unfinalized "
        "statements or unfinished backups");
     sqlite3_mutex_leave(db->mutex);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3BtreeEnterAll`
- 外部函数：`sqlite3BtreeIsInBackup`
- 外部函数：`sqlite3BtreeLeaveAll`
- 外部函数：`sqlite3ErrorWithMsg`
- 外部函数：`sqlite3VtabDisconnect`
- 外部函数：`sqlite3VtabUnlockList`
- 外部函数：`sqlite3_mutex_held`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqliteHashData`
- 外部函数：`sqliteHashFirst`
- 外部函数：`xV2`
- 大写宏：`SQL`
- 大写宏：`SQLITE_BUSY`
- 大写宏：`SQLITE_OMIT_VIRTUALTABLE`
- 大写宏：`SQLITE_TRACE_CLOSE`
- 大写宏：`UNUSED_PARAMETER`
- 外部类型：`Btree`
- 外部类型：`Call`
- 外部类型：`Do`
- 外部类型：`Force`
- 外部类型：`HashElem`
- 外部类型：`If`
- 外部类型：`Module`
- 外部类型：`Schema`
- 外部类型：`Table`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1ffddb0d10` → 本草稿移入 `cases/defect/auto-sqlite-1ffddb0d10/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
