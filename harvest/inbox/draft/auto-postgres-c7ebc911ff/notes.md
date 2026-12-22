# auto-postgres-c7ebc911ff

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#a55b908ff946cdd3ce32c0ba8e82288af1a89b0d](https://github.com/postgres/postgres/commit/a55b908ff946cdd3ce32c0ba8e82288af1a89b0d) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a55b908ff946cdd3ce32c0ba8e82288af1a89b0d (https://github.com/postgres/postgres/commit/a55b908ff946cdd3ce32c0ba8e82288af1a89b0d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 2141；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a55b908ff946cdd3ce32c0ba8e82288af1a89b0d Remove strftime workarounds for -Wformat-y2k :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2137,13 +2137,6 @@ check_ok(void)
 	}
 }
 
-/* Hack to suppress a warning about %x from some versions of gcc */
-static inline size_t
-my_strftime(char *s, size_t max, const char *fmt, const struct tm *tm)
-{
-	return strftime(s, max, fmt, tm);
-}
-
 /*
  * Determine likely date order from locale
  */
@@ -2170,7 +2163,7 @@ locale_date_order(const char *locale)
 	testtime.tm_mon = 10;		/* November, should come out as "11" */
 	testtime.tm_year = 133;		/* 2033 */
 
-	res = my_strftime(buf, sizeof(buf), "%x", &testtime);
+	res = strftime(buf, sizeof(buf), "%x", &testtime);
 
 	restore_global_locale(LC_TIME, save);
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_wsetlocale`
- 外部函数：`free`
- 外部函数：`pg_fatal`
- 外部函数：`setlocale`
- 外部函数：`strftime`
- 大写宏：`LC_TIME`
- 大写宏：`WIN32`
- 外部类型：`Determine`
- 外部类型：`Hack`
- 外部类型：`November`
- 外部类型：`size_t`
- 外部类型：`tm`
- 外部类型：`wchar_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-c7ebc911ff` → 本草稿移入 `cases/defect/auto-postgres-c7ebc911ff/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
