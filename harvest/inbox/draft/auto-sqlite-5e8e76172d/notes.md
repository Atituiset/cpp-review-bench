# auto-sqlite-5e8e76172d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#bdb1d84eef6e21c4c736c1ef3138b843a267b234](https://github.com/sqlite/sqlite/commit/bdb1d84eef6e21c4c736c1ef3138b843a267b234) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bdb1d84eef6e21c4c736c1ef3138b843a267b234 (https://github.com/sqlite/sqlite/commit/bdb1d84eef6e21c4c736c1ef3138b843a267b234)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 290；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bdb1d84eef6e21c4c736c1ef3138b843a267b234 Fix minor problems in the (undocumented, untested, and unsupported) :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -287,10 +287,11 @@ static int binfoCompute(sqlite3 *db, int pgno, BinfoCursor *pCsr){
   int nCell;
   int iCell;
 
-  rc = sqlite3_prepare_v2(db, 
-           "SELECT data FROM sqlite_dbpage('main') WHERE pgno=?1", -1,
+  rc = sqlite3_prepare_v2(db,
+           "SELECT data FROM sqlite_dbpage WHERE pgno=?1 AND schema=?2", -1,
            &pStmt, 0);
   if( rc ) return rc;
+  sqlite3_bind_text(pStmt, 2, pCsr->zSchema, -1, SQLITE_STATIC);
   pCsr->depth = 1;
   while(1){
     sqlite3_bind_int(pStmt, 1, pgno);
@@ -385,6 +386,10 @@ static int binfoColumn(
       sqlite3_result_int(ctx, pCsr->depth);
       break;
     }
+    case BINFO_COLUMN_SZPAGE: {
+      sqlite3_result_int(ctx, pCsr->szPage);
+      break;
+    }
     case BINFO_COLUMN_SCHEMA: {
       sqlite3_result_text(ctx, pCsr->zSchema, -1, SQLITE_STATIC);
       break;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_result_int`
- 外部函数：`sqlite3_result_text`
- 外部函数：`sqlite_dbpage`
- 大写宏：`FROM`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`WHERE`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5e8e76172d` → 本草稿移入 `cases/defect/auto-sqlite-5e8e76172d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
