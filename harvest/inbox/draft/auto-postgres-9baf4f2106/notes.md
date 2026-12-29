# auto-postgres-9baf4f2106

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#38938db4fe459518cf5bf8c7a86601a86087d967](https://github.com/postgres/postgres/commit/38938db4fe459518cf5bf8c7a86601a86087d967) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-29 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 7 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #38938db4fe459518cf5bf8c7a86601a86087d967 (https://github.com/postgres/postgres/commit/38938db4fe459518cf5bf8c7a86601a86087d967)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 420；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 38938db4fe459518cf5bf8c7a86601a86087d967 Remove strftime workaround for MinGW :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -415,45 +415,35 @@ dttofmtasc_replace(timestamp * ts, date dDate, int dow, struct tm *tm,
 					 * 4-digit year corresponding to the ISO week number.
 					 */
 				case 'G':
+					tm->tm_mon -= 1;
+					i = strftime(q, *pstr_len, "%G", tm);
+					if (i == 0)
+						return -1;
+					while (*q)
 					{
-						/* Keep compiler quiet - Don't use a literal format */
-						const char *fmt = "%G";
-
-						tm->tm_mon -= 1;
-						i = strftime(q, *pstr_len, fmt, tm);
-						if (i == 0)
-							return -1;
-						while (*q)
-						{
-							q++;
-							(*pstr_len)--;
-						}
-						tm->tm_mon += 1;
-						replace_type = PGTYPES_TYPE_NOTHING;
+						q++;
+						(*pstr_len)--;
 					}
+					tm->tm_mon += 1;
+					replace_type = PGTYPES_TYPE_NOTHING;
 					break;
 
 					/*
 					 * Like %G, but without century, i.e., with a 2-digit year
 					 * (00-99).
 					 */
 				case 'g':
+					tm->tm_mon -= 1;
+					i = strftime(q, *pstr_len, "%g", tm);
+					if (i == 0)
+						return -1;
+					while (*q)
 					{
-						/* Keep compiler quiet - Don't use a literal format */
-						const char *fmt = "%g";
-
-						tm->tm_mon -= 1;
-						i = strftime(q, *pstr_len, fmt, tm);
-						if (i == 0)
-							return -1;
-						while (*q)
-						{
-							q++;
-							(*pstr_len)--;
-						}
-						tm->tm_mon += 1;
-						replace_type = PGTYPES_TYPE_NOTHING;
+						q++;
+						(*pstr_len)--;
 					}
+					tm->tm_mon += 1;
+					replace_type = PGTYPES_TYPE_NOTHING;
 					break;
 					/* hour (24 hour clock) with leading zeroes */
 				case 'H':
@@ -596,20 +586,15 @@ dttofmtasc_replace(timestamp * ts, date dDate, int dow, struct tm *tm,
 					 * decimal number.
 					 */
 				case 'V':
+					i = strftime(q, *pstr_len, "%V", tm);
+					if (i == 0)
+						return -1;
+					while (*q)
 					{
-						/* Keep compiler quiet - Don't use a literal format */
-						const char *fmt = "%V";
-
-						i = strftime(q, *pstr_len, fmt, tm);
-						if (i == 0)
-							return -1;
-						while (*q)
-						{
-							q++;
-							(*pstr_len)--;
-						}
-						replace_type = PGTYPES_TYPE_NOTHING;
+						q++;
+						(*pstr_len)--;
 					}
+					replace_type = PGTYPES_TYPE_NOTHING;
 					break;
 
 					/*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`hour`
- 外部函数：`strftime`
- 大写宏：`ISO`
- 大写宏：`PGTYPES_TYPE_NOTHING`
- 外部类型：`Don`
- 外部类型：`Keep`
- 外部类型：`Like`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-9baf4f2106` → 本草稿移入 `cases/defect/auto-postgres-9baf4f2106/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
