# auto-sqlite-1277ad1237

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#3dd3417a3fe0ed4eb02079b7174cc1fa220bee50](https://github.com/sqlite/sqlite/commit/3dd3417a3fe0ed4eb02079b7174cc1fa220bee50) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 118 |
| 编译错误数（gcc syntax-only） | 21（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #3dd3417a3fe0ed4eb02079b7174cc1fa220bee50 (https://github.com/sqlite/sqlite/commit/3dd3417a3fe0ed4eb02079b7174cc1fa220bee50)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 4747；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 3dd3417a3fe0ed4eb02079b7174cc1fa220bee50 Allow WINDOW definitions to refer to windows declared later in the list, as well as earlier, as postgres does. Fix for r :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4744,7 +4744,7 @@ void sqlite3WindowUpdate(Parse*, Window*, Window*, FuncDef*);
 Window *sqlite3WindowDup(sqlite3 *db, Expr *pOwner, Window *p);
 Window *sqlite3WindowListDup(sqlite3 *db, Window *p);
 void sqlite3WindowFunctions(void);
-void sqlite3WindowChain(Parse*, Window*, Window*);
+int sqlite3WindowChain(Parse*, Window*, Window*);
 Window *sqlite3WindowAssemble(Parse*, Window*, ExprList*, ExprList*, Token*);
 #else
 # define sqlite3WindowDelete(a,b)
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`code`
- 外部函数：`insert`
- 外部函数：`int`
- 外部函数：`prepare`
- 外部函数：`s3_vtab_on_conflict`
- 外部函数：`setlk_timeout`
- 外部函数：`sqlite3WindowAssemble`
- 外部函数：`sqlite3WindowChain`
- 外部函数：`sqlite3WindowDelete`
- 外部函数：`sqlite3WindowDup`
- 外部函数：`sqlite3WindowFunctions`
- 外部函数：`sqlite3WindowListDup`
- 外部函数：`sqlite3_changes`
- 外部函数：`sqlite3_create_module`
- 外部函数：`sqlite3_prepare`
- 外部函数：`sqlite3_preupdate_hook`
- 外部函数：`sqlite3_set_clientdata`
- 外部函数：`sqlite3_total_changes`
- 外部函数：`void`
- 外部函数：`xCommitCallback`
- 外部函数：`xOpen`
- 外部函数：`xRollbackCallback`
- 大写宏：`ADD`
- 大写宏：`ANALYZE`
- 大写宏：`ATTACH`
- 大写宏：`BINARY`
- 大写宏：`COLUMN`
- 大写宏：`NULL`
- 大写宏：`ROWID`
- 大写宏：`SQL`
- 大写宏：`SQLITE_`
- 大写宏：`SQLITE_ENABLE_PREUPDATE_HOOK`
- 大写宏：`SQLITE_ENABLE_SETLK_TIMEOUT`
- 大写宏：`SQLITE_ENABLE_UNLOCK_NOTIFY`
- 大写宏：`SQLITE_LIMIT_RECURSION`
- 大写宏：`SQLITE_LOCKED`
- 大写宏：`SQLITE_MAX_RECURSION`
- 大写宏：`SQLITE_OMIT_AUTHORIZATION`
- 大写宏：`SQLITE_OMIT_DEPRECATED`
- 大写宏：`SQLITE_OMIT_PROGRESS_CALLBACK`
- 大写宏：`SQLITE_OMIT_VIRTUALTABLE`
- 大写宏：`SQLITE_OMIT_WAL`
- 大写宏：`SQLITE_TRACE`
- 大写宏：`SQLITE_TRACE_LEGACY`
- 大写宏：`STATIC_MAIN`
- 大写宏：`TEMP`
- 大写宏：`TRUE`
- 大写宏：`VACUUM`
- 外部类型：`Access`
- 外部类型：`All`
- 外部类型：`Allocated`
- 外部类型：`Argument`
- 外部类型：`Array`
- 外部类型：`Autovac`
- 外部类型：`Blocking`
- 外部类型：`Building`
- 外部类型：`Busy`
- 外部类型：`BusyHandler`
- 外部类型：`Byte`
- 外部类型：`Client`
- 外部类型：`CollSeq`
- 外部类型：`Connection`
- 外部类型：`Context`
- 外部类型：`Current`
- 外部类型：`Db`
- 外部类型：`DbClientData`
- 外部类型：`Default`
- 外部类型：`Destructor`
- 外部类型：`Disconnect`
- 外部类型：`Do`
- 外部类型：`Errno`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`First`
- 外部类型：`Flags`
- 外部类型：`Hash`
- 外部类型：`Highwater`
- 外部类型：`If`
- 外部类型：`Information`
- 外部类型：`Interface`
- 外部类型：`Invoked`
- 外部类型：`Last`
- 外部类型：`Limits`
- 外部类型：`List`
- 外部类型：`Lookaside`
- 外部类型：`Maximum`
- 外部类型：`MemDB`
- 外部类型：`Most`
- 外部类型：`Net`
- 外部类型：`Next`
- 外部类型：`Number`
- 外部类型：`OOMs`
- 外部类型：`OP_SqlExec`
- 外部类型：`OP_VDestroy`
- 外部类型：`Pagesize`
- 外部类型：`Parse`
- 外部类型：`Pgno`
- 外部类型：`PreUpdate`
- 外部类型：`Profiling`
- 外部类型：`Registered`
- 外部类型：`Rootpage`
- 外部类型：`Savepoint`
- 外部类型：`See`
- 外部类型：`Significant`
- 外部类型：`Spacer`
- 外部类型：`Static`
- 外部类型：`Text`
- 外部类型：`The`
- 外部类型：`They`
- 外部类型：`Token`
- 外部类型：`True`
- 外部类型：`Unlock`
- 外部类型：`VDBEs`
- 外部类型：`VTable`
- 外部类型：`Value`
- 外部类型：`Vdbe`
- 外部类型：`Virtual`
- 外部类型：`VtabCtx`
- 外部类型：`When`
- 外部类型：`Which`
- 外部类型：`Window`
- 外部类型：`uint32_t`
- 外部类型：`uint8_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1277ad1237` → 本草稿移入 `cases/defect/auto-sqlite-1277ad1237/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
