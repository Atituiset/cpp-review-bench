# auto-sqlite-58f55560d4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2](https://github.com/sqlite/sqlite/commit/5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 4 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2 (https://github.com/sqlite/sqlite/commit/5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5f0981a0031fdf2d6ce4eaa1899a2802e4e8e3a2 Add the SQLITE_DEFAULT_CTES compile-time option, which sets the initial  :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3055,6 +3055,9 @@ static const int aHardLimit[] = {
 #if SQLITE_MAX_TRIGGER_STEPS<0 || SQLITE_MAX_TRIGGER_STEPS>65535
 # error SQLITE_MAX_TRIGGER_STEPS must be between 0 and 65535
 #endif
+#if SQLITE_MAX_CTES<0 || SQLITE_DEFAULT_CTES<0
+# error SQLITE_MAX_CTES and SQLITE_DEFAULT_CTES must not be negative
+#endif
 #if SQLITE_MAX_RECURSION<0 \
  || (SQLITE_MAX_RECURSION>0 && SQLITE_MAX_RECURSION<5)
 # error SQLITE_MAX_RECURSION must be either 0 or at least 5
@@ -3506,6 +3509,7 @@ static int openDatabase(
   assert( sizeof(db->aLimit)==sizeof(aHardLimit) );
   memcpy(db->aLimit, aHardLimit, sizeof(db->aLimit));
   db->aLimit[SQLITE_LIMIT_WORKER_THREADS] = SQLITE_DEFAULT_WORKER_THREADS;
+  db->aLimit[SQLITE_LIMIT_CTES] = SQLITE_DEFAULT_CTES;
   db->autoCommit = 1;
   db->nextAutovac = -1;
   db->szMmap = sqlite3GlobalConfig.szMmap;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memcpy`
- 大写宏：`SQLITE_DEFAULT_WORKER_THREADS`
- 大写宏：`SQLITE_LIMIT_WORKER_THREADS`
- 大写宏：`SQLITE_MAX_RECURSION`
- 大写宏：`SQLITE_MAX_TRIGGER_STEPS`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-58f55560d4` → 本草稿移入 `cases/defect/auto-sqlite-58f55560d4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
