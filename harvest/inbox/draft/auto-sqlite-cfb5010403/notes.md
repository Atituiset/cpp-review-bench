# auto-sqlite-cfb5010403

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#18fddd4ce309d04f749e8578740808088fe683a4](https://github.com/sqlite/sqlite/commit/18fddd4ce309d04f749e8578740808088fe683a4) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 2 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #18fddd4ce309d04f749e8578740808088fe683a4 (https://github.com/sqlite/sqlite/commit/18fddd4ce309d04f749e8578740808088fe683a4)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 326；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 18fddd4ce309d04f749e8578740808088fe683a4 Need one extra byte allocated for a poslist in the worst-case scenario. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -318,12 +318,14 @@ int sqlite3Fts5HashWrite(
     ** is:
     **
     **     + 9 bytes for a new rowid,
-    **     + 4 byte reserved for the "poslist size" varint.
+    **     + 5 bytes reserved for the "poslist size" varint. This is 4
+    **       bytes for the size of the previous poslist (which already
+    **       has 1 byte reserved) and 1 byte for the new poslist,
     **     + 1 byte for a "new column" byte,
     **     + 3 bytes for a new column number (16-bit max) as a varint,
     **     + 5 bytes for the new position offset (32-bit max).
     */
-    if( (p->nAlloc - p->nData) < (9 + 4 + 1 + 3 + 5) ){
+    if( (p->nAlloc - p->nData) < (9 + 5 + 1 + 3 + 5) ){
       sqlite3_int64 nNewSz = (i64)p->nAlloc * 2;
       Fts5HashEntry *pNew;
       Fts5HashEntry **pp;
@@ -337,7 +339,7 @@ int sqlite3Fts5HashWrite(
     }
     nIncr -= p->nData;
   }
-  assert( (p->nAlloc - p->nData) >= (9 + 4 + 1 + 3 + 5) );
+  assert( (p->nAlloc - p->nData) >= (9 + 5 + 1 + 3 + 5) );
 
   pPtr = (u8*)p;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`offset`
- 外部类型：`Fts5HashEntry`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-cfb5010403` → 本草稿移入 `cases/defect/auto-sqlite-cfb5010403/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
