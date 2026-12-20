# auto-postgres-b8590331a5

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f413d3eb2a31815536924a1f1bb5d2171b407500](https://github.com/postgres/postgres/commit/f413d3eb2a31815536924a1f1bb5d2171b407500) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f413d3eb2a31815536924a1f1bb5d2171b407500 (https://github.com/postgres/postgres/commit/f413d3eb2a31815536924a1f1bb5d2171b407500)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f413d3eb2a31815536924a1f1bb5d2171b407500 Modernize our handling of EAGAIN/EWOULDBLOCK and other errno symbols. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -914,9 +914,7 @@ errcode_for_file_access(void)
 			/* Permission-denied failures */
 		case EPERM:				/* Not super-user */
 		case EACCES:			/* Permission denied */
-#ifdef EROFS
 		case EROFS:				/* Read only file system */
-#endif
 			edata->sqlerrcode = ERRCODE_INSUFFICIENT_PRIVILEGE;
 			break;
 
@@ -933,7 +931,7 @@ errcode_for_file_access(void)
 			/* Wrong object type or state */
 		case ENOTDIR:			/* Not a directory */
 		case EISDIR:			/* Is a directory */
-#if defined(ENOTEMPTY) && (ENOTEMPTY != EEXIST) /* same code on AIX */
+#if ENOTEMPTY != EEXIST			/* same code on AIX */
 		case ENOTEMPTY:			/* Directory not empty */
 #endif
 			edata->sqlerrcode = ERRCODE_WRONG_OBJECT_TYPE;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendStringInfo`
- 外部函数：`appendStringInfoString`
- 外部函数：`backtrace_cleanup`
- 外部函数：`lengthof`
- 外部函数：`on_proc_exit`
- 外部函数：`wchar2char`
- 大写宏：`AIX`
- 大写宏：`BOOL`
- 大写宏：`DUPLICATE_SAME_ACCESS`
- 大写宏：`DWORD`
- 大写宏：`DWORD64`
- 大写宏：`EACCES`
- 大写宏：`EEXIST`
- 大写宏：`EISDIR`
- 大写宏：`ENOTDIR`
- 大写宏：`ENOTEMPTY`
- 大写宏：`EPERM`
- 大写宏：`EROFS`
- 大写宏：`ERRCODE_INSUFFICIENT_PRIVILEGE`
- 大写宏：`ERRCODE_WRONG_OBJECT_TYPE`
- 大写宏：`FALSE`
- 大写宏：`IMAGEHLP_LINEW64`
- 大写宏：`MAX_PATH`
- 大写宏：`MAX_SYM_NAME`
- 大写宏：`NULL`
- 大写宏：`PSYMBOL_INFOW`
- 大写宏：`SYMBOL_INFOW`
- 大写宏：`SYMOPT_DEFERRED_LOADS`
- 大写宏：`SYMOPT_FAIL_CRITICAL_ERRORS`
- 大写宏：`SYMOPT_LOAD_LINES`
- 大写宏：`SYMOPT_UNDNAME`
- 大写宏：`TRUE`
- 大写宏：`UTF`
- 外部类型：`Conversion`
- 外部类型：`Convert`
- 外部类型：`Currently`
- 外部类型：`Datum`
- 外部类型：`Directory`
- 外部类型：`FileName`
- 外部类型：`Is`
- 外部类型：`LineNumber`
- 外部类型：`MaxNameLen`
- 外部类型：`Name`
- 外部类型：`Not`
- 外部类型：`Permission`
- 外部类型：`Read`
- 外部类型：`SizeOfStruct`
- 外部类型：`Start`
- 外部类型：`SymInitialize`
- 外部类型：`This`
- 外部类型：`Try`
- 外部类型：`We`
- 外部类型：`Windows`
- 外部类型：`Wrong`
- 外部类型：`size_t`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-b8590331a5` → 本草稿移入 `cases/defect/auto-postgres-b8590331a5/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
