# auto-postgres-95b9fca546

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#c5a0f8332ecd415182ae0db13615db56e29326f8](https://github.com/postgres/postgres/commit/c5a0f8332ecd415182ae0db13615db56e29326f8) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 4 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c5a0f8332ecd415182ae0db13615db56e29326f8 (https://github.com/postgres/postgres/commit/c5a0f8332ecd415182ae0db13615db56e29326f8)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c5a0f8332ecd415182ae0db13615db56e29326f8 Recheck partition index attachment after locking it :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1470,11 +1470,29 @@ DefineIndex(ParseState *pstate,
 					Relation	cldidx;
 					IndexInfo  *cldIdxInfo;
 
-					/* this index is already partition of another one */
+					/* is this index already a partition of another one? */
 					if (has_superclass(cldidxid))
 						continue;
 
 					cldidx = index_open(cldidxid, lockmode);
+
+					/*
+					 * Now that we hold the lock, recheck the condition in
+					 * case the index was concurrently attached to some other
+					 * parent index while we waited.
+					 *
+					 * The unlocked check above cannot give a stale true
+					 * answer, because the lock we hold on the partition
+					 * prevents detaching it or dropping the parent index; it
+					 * only serves to avoid locking indexes we were going to
+					 * skip anyway.
+					 */
+					if (has_superclass(cldidxid))
+					{
+						index_close(cldidx, lockmode);
+						continue;
+					}
+
 					cldIdxInfo = BuildIndexInfo(cldidx);
 					if (CompareIndexInfo(cldIdxInfo, indexInfo,
 										 cldidx->rd_indcollation,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`has_superclass`
- 外部函数：`index_open`
- 外部类型：`IndexInfo`
- 外部类型：`Relation`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-95b9fca546` → 本草稿移入 `cases/defect/auto-postgres-95b9fca546/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
