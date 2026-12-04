# auto-sqlite-8b30a52539

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ad0675841e137c20bacbb3bc71b426f0cf9233e1](https://github.com/sqlite/sqlite/commit/ad0675841e137c20bacbb3bc71b426f0cf9233e1) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ad0675841e137c20bacbb3bc71b426f0cf9233e1 (https://github.com/sqlite/sqlite/commit/ad0675841e137c20bacbb3bc71b426f0cf9233e1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ad0675841e137c20bacbb3bc71b426f0cf9233e1 When generating changesets and patchsets, have the session module consider primary key values to refer to the same row o :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -351,6 +351,26 @@ void sqlite3session_table_filter(
 ** active, the resulting changeset will contain an UPDATE change instead of
 ** a DELETE and an INSERT.
 **
+** The sessions module considers primary key values to be the same only if
+** they have identical types and byte-for-byte identical content. This is
+** slightly different from the way it is defined in SQL in some cases,
+** especially when PRIMARY KEY columns use a collation sequence other than
+** "BINARY". For example, in the following:
+**
+** <pre>
+**      CREATE TABLE t1(a COLLATE nocase PRIMARY KEY, b);
+**
+**      UPDATE t1 SET a = 'ab', b = ?  WHERE a = 'AB';
+**      UPDATE t1 SET a = 2.0, b = ?  WHERE a = 2 AND typeof(a)=='integer';
+** </pre>
+**
+** the effects of both of the UPDATE statements (assuming they each modify a
+** single row) are recorded as a separate DELETE and INSERT within the
+** changeset. Even though a single row is modified in both cases, the
+** session module sees them as two different rows because the primary
+** key values before and after the UPDATE, although equal in SQL, do
+** not have exactly the same type and content. 
+**
 ** When a session object is disabled (see the [sqlite3session_enable()] API),
 ** it does not accumulate records when rows are inserted, updated or deleted.
 ** This may appear to have some counter-intuitive effects if a single row
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`disabled`
- 外部函数：`sqlite3session_enable`
- 大写宏：`API`
- 大写宏：`DELETE`
- 大写宏：`INSERT`
- 大写宏：`UPDATE`
- 外部类型：`This`
- 外部类型：`When`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-8b30a52539` → 本草稿移入 `cases/defect/auto-sqlite-8b30a52539/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
