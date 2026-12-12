# auto-sqlite-5ab451e096

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#d5745949f296ad75807d87e1697f87cf683efa15](https://github.com/sqlite/sqlite/commit/d5745949f296ad75807d87e1697f87cf683efa15) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-12 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 12 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d5745949f296ad75807d87e1697f87cf683efa15 (https://github.com/sqlite/sqlite/commit/d5745949f296ad75807d87e1697f87cf683efa15)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 285；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d5745949f296ad75807d87e1697f87cf683efa15 Harden the VTAB interface so that implementations can invoke recursive :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -266,10 +266,14 @@ static VTable *vtabDisconnectAll(sqlite3 *db, Table *p){
 /*
 ** Table *p is a virtual table. This function removes the VTable object
 ** for table *p associated with database connection db from the linked
-** list in p->pVTab. It also decrements the VTable ref count. This is
-** used when closing database connection db to free all of its VTable
-** objects without disturbing the rest of the Schema object (which may
-** be being used by other shared-cache connections).
+** list in p->pVTab and moves it to the db->pDisconnect list.  The caller
+** must later call sqlite3VtabUnlockList() to decrement the VTable ref
+** count.  This is used when closing database connection db to free all
+** of its VTable objects without disturbing the rest of the Schema object
+** (which may be being used by other shared-cache connections).
+**
+** The xDisconnect method is not called here because it might run SQL
+** that changes the schema while the caller is walking it.
 */
 void sqlite3VtabDisconnect(sqlite3 *db, Table *p){
   VTable **ppVTab;
@@ -282,7 +286,8 @@ void sqlite3VtabDisconnect(sqlite3 *db, Table *p){
     if( (*ppVTab)->db==db  ){
       VTable *pVTab = *ppVTab;
       *ppVTab = pVTab->pNext;
-      sqlite3VtabUnlock(pVTab);
+      pVTab->pNext = db->pDisconnect;
+      db->pDisconnect = pVTab;
       break;
     }
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3VtabDisconnect`
- 外部函数：`xDestroy`
- 外部函数：`xDisconnect`
- 大写宏：`SQLITE_STATE_OPEN`
- 大写宏：`SQLITE_STATE_ZOMBIE`
- 外部类型：`It`
- 外部类型：`Module`
- 外部类型：`Schema`
- 外部类型：`Table`
- 外部类型：`This`
- 外部类型：`VTable`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5ab451e096` → 本草稿移入 `cases/defect/auto-sqlite-5ab451e096/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
