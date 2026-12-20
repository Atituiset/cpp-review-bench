# auto-postgres-5abfca38e4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#5c6276d533ed519c615c5d60692c95888f171340](https://github.com/postgres/postgres/commit/5c6276d533ed519c615c5d60692c95888f171340) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 51（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5c6276d533ed519c615c5d60692c95888f171340 (https://github.com/postgres/postgres/commit/5c6276d533ed519c615c5d60692c95888f171340)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 305；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5c6276d533ed519c615c5d60692c95888f171340 Don't use Assert() for the invalid UTF8 checks in case_test.c :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -302,11 +302,23 @@ tfunc_fold(char *dst, size_t dstsize, const char *src,
 }
 
 static void
-test_convert_case(void)
+test_invalid_utf8(const char *src, size_t srclen, size_t expected)
 {
 	size_t		needed;
 	size_t		consumed;
 
+	needed = unicode_strfold(NULL, 0, src, srclen, &consumed, false);
+	if (needed != expected || consumed != expected)
+	{
+		printf("case_test: invalid UTF8 test FAILURE: needed %zu consumed %zu expected %zu\n",
+			   needed, consumed, expected);
+		exit(1);
+	}
+}
+
+static void
+test_convert_case(void)
+{
 	/* test string with no case changes */
 	test_convert(tfunc_lower, "√∞", "√∞");
 	/* test adjust-to-cased behavior */
@@ -332,11 +344,9 @@ test_convert_case(void)
 	test_convert(tfunc_title, "\uFF11a", "\uFF11a");
 
 	/* invalid UTF8: truncated multibyte sequence */
-	needed = unicode_strfold(NULL, 0, "abc\xCE", 4, &consumed, false);
-	Assert(needed == 3 && consumed == 3);
+	test_invalid_utf8("abc\xCE", 4, 3);
 	/* invalid UTF8: leading byte invalid length */
-	needed = unicode_strfold(NULL, 0, "abc\xF8xyz", 7, &consumed, false);
-	Assert(needed == 3 && consumed == 3);
+	test_invalid_utf8("abc\xF8xyz", 7, 3);
 
 #ifdef USE_ICU
 	icu_test_full("");
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`exit`
- 外部函数：`free`
- 外部函数：`malloc`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`pg_u_isalnum`
- 外部函数：`printf`
- 外部函数：`strcmp`
- 外部函数：`strlen`
- 外部函数：`tfunc`
- 外部函数：`ucasemap_utf8FoldCase`
- 外部函数：`ucasemap_utf8ToLower`
- 外部函数：`ucasemap_utf8ToTitle`
- 外部函数：`ucasemap_utf8ToUpper`
- 外部函数：`unicode_strfold`
- 外部函数：`unicode_strlower`
- 外部函数：`unicode_strtitle`
- 外部函数：`unicode_strupper`
- 外部函数：`unicode_utf8len`
- 外部函数：`utf8_to_unicode`
- 大写宏：`FAILURE`
- 大写宏：`NUL`
- 大写宏：`NULL`
- 大写宏：`USE_ICU`
- 大写宏：`UTF8`
- 大写宏：`U_ZERO_ERROR`
- 外部类型：`TestFunc`
- 外部类型：`UErrorCode`
- 外部类型：`WordBoundaryState`
- 外部类型：`char32_t`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-5abfca38e4` → 本草稿移入 `cases/defect/auto-postgres-5abfca38e4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
