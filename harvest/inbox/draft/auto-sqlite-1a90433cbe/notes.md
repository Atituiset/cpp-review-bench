# auto-sqlite-1a90433cbe

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#613060922176a9813b3190e9fcfbab2392d02320](https://github.com/sqlite/sqlite/commit/613060922176a9813b3190e9fcfbab2392d02320) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 56 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #613060922176a9813b3190e9fcfbab2392d02320 (https://github.com/sqlite/sqlite/commit/613060922176a9813b3190e9fcfbab2392d02320)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 613060922176a9813b3190e9fcfbab2392d02320 Exploratory changes toward improved handling of schema changes occurring :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -933,10 +933,17 @@ static int sqlite3Step(Vdbe *p){
 #endif /* SQLITE_OMIT_EXPLAIN */
   {
     db->nVdbeExec++;
+    p->bInExec = 1;
     rc = sqlite3VdbeExec(p);
+    p->bInExec = 0;
     db->nVdbeExec--;
   }
 
+  /* Do any schema reset that was deferred while bytecode was running */
+  if( db->bPendingSchemaReset && db->nVdbeExec==0 ){
+    sqlite3ResetOneSchema(db, -1, 0);
+  }
+
   if( rc==SQLITE_ROW ){
     assert( p->rc==SQLITE_OK );
     assert( db->mallocFailed==0 );
@@ -994,6 +1001,10 @@ int sqlite3_step(sqlite3_stmt *pStmt){
   }
   db = v->db;
   sqlite3_mutex_enter(db->mutex);
+
+  /* A statement that has already returned rows cannot be restarted */
+  if( v->pResultRow ) cnt = SQLITE_MAX_SCHEMA_RETRY;
+
   while( (rc = sqlite3Step(v))==SQLITE_SCHEMA
          && cnt++ < SQLITE_MAX_SCHEMA_RETRY ){
     int savedPc = v->pc;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3ApiExit`
- 外部函数：`sqlite3BtreeEnter`
- 外部函数：`sqlite3BtreeLeave`
- 外部函数：`sqlite3BtreePager`
- 外部函数：`sqlite3OsCurrentTimeInt64`
- 外部函数：`sqlite3PagerWalCallback`
- 外部函数：`sqlite3VdbeExec`
- 外部函数：`sqlite3VdbeList`
- 外部函数：`sqlite3VdbeReset`
- 外部函数：`sqlite3VdbeRewind`
- 外部函数：`sqlite3VdbeTransferError`
- 外部函数：`sqlite3_mutex_enter`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqlite3_step`
- 外部函数：`xProfile`
- 外部函数：`xV2`
- 外部函数：`xWalCallback`
- 大写宏：`ALWAYS`
- 大写宏：`SQL`
- 大写宏：`SQLITE_BUSY`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_LOCKED`
- 大写宏：`SQLITE_MISUSE`
- 大写宏：`SQLITE_MISUSE_BKPT`
- 大写宏：`SQLITE_NOINLINE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NOMEM_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_OMIT_AUTORESET`
- 大写宏：`SQLITE_OMIT_DEPRECATED`
- 大写宏：`SQLITE_OMIT_EXPLAIN`
- 大写宏：`SQLITE_OMIT_TRACE`
- 大写宏：`SQLITE_OMIT_WAL`
- 大写宏：`SQLITE_PREPARE_SAVESQL`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_SCHEMA`
- 大写宏：`SQLITE_TRACE_PROFILE`
- 大写宏：`SQLITE_TRACE_XPROFILE`
- 大写宏：`UNUSED_PARAMETER`
- 大写宏：`VDBE_HALT_STATE`
- 大写宏：`VDBE_READY_STATE`
- 大写宏：`VDBE_RUN_STATE`
- 外部类型：`As`
- 外部类型：`Btree`
- 外部类型：`But`
- 外部类型：`If`
- 外部类型：`Nevertheless`
- 外部类型：`Set`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Vdbe`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1a90433cbe` → 本草稿移入 `cases/defect/auto-sqlite-1a90433cbe/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
