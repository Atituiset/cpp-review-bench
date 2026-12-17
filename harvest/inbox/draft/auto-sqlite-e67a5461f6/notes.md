# auto-sqlite-e67a5461f6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#2e21a28e8d6f579abceae3e995797a866e83356e](https://github.com/sqlite/sqlite/commit/2e21a28e8d6f579abceae3e995797a866e83356e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2e21a28e8d6f579abceae3e995797a866e83356e (https://github.com/sqlite/sqlite/commit/2e21a28e8d6f579abceae3e995797a866e83356e)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 192；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2e21a28e8d6f579abceae3e995797a866e83356e Fix a buffer overflow in fts5 when merging prefix indexes. Report [bugs:/info/2026-12-16T02:03:22Z | 2026-12-16T02:03:22 :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -189,8 +189,13 @@ int sqlite3Fts5PoslistNext64(
       iOff = ((i64)iVal) << 32;
       assert( iOff>=0 );
       fts5FastGetVarint32(a, i, iVal);
-      if( iVal<2 ){
-        /* This is a corrupt record. So stop parsing it here. */
+      if( iVal<2 || i>n ){
+        /* This is a corrupt record. The "iVal<2" case is a malformed
+        ** position. The "i>n" case is a column marker that is the last
+        ** thing in the position list, so that the two varints above were
+        ** read from the bytes that follow it (the next entry's rowid delta
+        ** and size, or buffer padding) instead of from this position list.
+        ** Either way, stop parsing the record here. */
         *piOff = -1;
         return 1;
       }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`fts5FastGetVarint32`
- 外部类型：`So`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-e67a5461f6` → 本草稿移入 `cases/defect/auto-sqlite-e67a5461f6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
