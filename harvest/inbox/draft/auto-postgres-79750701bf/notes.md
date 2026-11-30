# auto-postgres-79750701bf

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#04475b6cf82c3a2ec2f16f964d1b21edf3657cb2](https://github.com/postgres/postgres/commit/04475b6cf82c3a2ec2f16f964d1b21edf3657cb2) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 52 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #04475b6cf82c3a2ec2f16f964d1b21edf3657cb2 (https://github.com/postgres/postgres/commit/04475b6cf82c3a2ec2f16f964d1b21edf3657cb2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 5422；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 04475b6cf82c3a2ec2f16f964d1b21edf3657cb2 Add ASCII fast path to Unicode normalization functions :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -35,6 +35,7 @@
 #include "parser/scansup.h"
 #include "port/pg_bswap.h"
 #include "regex/regex.h"
+#include "utils/ascii.h"
 #include "utils/builtins.h"
 #include "utils/guc.h"
 #include "utils/lsyscache.h"
@@ -167,6 +168,8 @@ static void text_format_string_conversion(StringInfo buf, char conversion,
 										  int flags, int width);
 static void text_format_append_string(StringInfo buf, const char *str,
 									  int flags, int width);
+static UnicodeNormalizationForm unicode_norm_form_from_text(text *formtxt);
+static int	valid_ascii_prefix_len(const unsigned char *s, int len);
 
 
 /*****************************************************************************
@@ -5419,8 +5422,10 @@ getClosestMatch(ClosestMatchState *state)
  */
 
 static UnicodeNormalizationForm
-unicode_norm_form_from_string(const char *formstr)
+unicode_norm_form_from_text(text *formtxt)
 {
+	const char *formstr = VARDATA_ANY(formtxt);
+	int			formlen = VARSIZE_ANY_EXHDR(formtxt);
 	UnicodeNormalizationForm form = -1;
 
 	/*
@@ -5431,18 +5436,18 @@ unicode_norm_form_from_string(const char *formstr)
 				(errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
 				 errmsg("Unicode normalization can only be performed if server encoding is UTF8")));
 
-	if (pg_strcasecmp(formstr, "NFC") == 0)
+	if (formlen == 3 && pg_strncasecmp(formstr, "NFC", 3) == 0)
 		form = UNICODE_NFC;
-	else if (pg_strcasecmp(formstr, "NFD") == 0)
+	else if (formlen == 3 && pg_strncasecmp(formstr, "NFD", 3) == 0)
 		form = UNICODE_NFD;
-	else if (pg_strcasecmp(formstr, "NFKC") == 0)
+	else if (formlen == 4 && pg_strncasecmp(formstr, "NFKC", 4) == 0)
 		form = UNICODE_NFKC;
-	else if (pg_strcasecmp(formstr, "NFKD") == 0)
+	else if (formlen == 4 && pg_strncasecmp(formstr, "NFKD", 4) == 0)
 		form = UNICODE_NFKD;
 	else
 		ereport(ERROR,
 				(errcode(ERRCODE_INVALID_PARAMETER_VALUE),
-				 errmsg("invalid normalization form: %s", formstr)));
+				 errmsg("invalid normalization form: %s", text_to_cstring(formtxt))));
 
 	return form;
 }
@@ -5475,6 +5480,35 @@ icu_unicode_version(PG_FUNCTION_ARGS)
 		PG_RETURN_NULL();
 }
 
+/*
+ * Return the length of an initial portion of s[0..len) that is valid ASCII,
+ * that is, contains no zero bytes and no bytes with the high bit set, or
+ * len if all of it is.  The result can be a little short of the full valid
+ * ASCII prefix; callers must not rely on it being exact.
+ */
+static int
+valid_ascii_prefix_len(const unsigned char *s, int len)
+{
+	int			chunk_len = len - (len % sizeof(Vector8));
+
+	/*
+	 * is_valid_ascii() requires a length that is a multiple of
+	 * sizeof(Vector8), so check one chunk at a time with it and then the
+	 * remainder byte by byte.  A failure inside a chunk is reported at the
+	 * start of that chunk, so the result can be up to sizeof(Vector8) - 1
+	 * bytes short of the full valid ASCII prefix.
+	 */
+	for (int i = 0; i < chunk_len; i += sizeof(Vector8))
+		if (!is_valid_ascii(s + i, sizeof(Vector8)))
+			return i;
+
+	for (int i = chunk_len; i < len; i++)
+		if (s[i] == 0 || IS_HIGHBIT_SET(s[i]))
+			return i;
+
+	return len;
+}
+
 /*
  * Check whether the string contains only assigned Unicode code
  * points. Requires that the database encoding is UTF-8.
@@ -5484,17 +5518,31 @@ unicode_assigned(PG_FUNCTION_ARGS)
 {
 	text	   *input = PG_GETARG_TEXT_PP(0);
 	unsigned char *p;
-	int			size;
+	unsigned char *end;
+	int			len;
+	int			start;
 
 	if (GetDatabaseEncoding() != PG_UTF8)
 		ereport(ERROR,
 				(errcode(ERRCODE_FEATURE_NOT_SUPPORTED),
 				 errmsg("Unicode categorization can only be performed if server encoding is UTF8")));
 
-	/* convert to char32_t */
-	size = pg_mbstrlen_with_len(VARDATA_ANY(input), VARSIZE_ANY_EXHDR(input));
-	p = (unsigned char *) VARDATA_ANY(input);
-	for (int i = 0; i < size; i++)
+	/* ASCII code points are always assigned, so only check the rest */
+	len = VARSIZE_ANY_EXHDR(input);
+	start = valid_ascii_prefix_len((unsigned char *) VARDATA_ANY(input), len);
+	if (start == len)
+		PG_RETURN_
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendStringInfoSpaces`
- 外部函数：`appendStringInfoString`
- 外部函数：`check`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errmsg`
- 外部函数：`memcpy`
- 外部函数：`palloc`
- 外部函数：`palloc_array`
- 外部函数：`pfree`
- 外部函数：`pg_detoast_datum_packed`
- 外部函数：`pg_mbstrlen`
- 外部函数：`pg_mbstrlen_with_len`
- 外部函数：`pg_strcasecmp`
- 外部函数：`pg_utf_mblen`
- 外部函数：`unconstify`
- 外部函数：`unicode_category`
- 外部函数：`unicode_is_normalized_quickcheck`
- 外部函数：`unicode_normalize`
- 外部函数：`unicode_to_utf8`
- 外部函数：`utf8_to_unicode`
- 大写宏：`ERRCODE_FEATURE_NOT_SUPPORTED`
- 大写宏：`ERRCODE_INVALID_PARAMETER_VALUE`
- 大写宏：`ERRCODE_NUMERIC_VALUE_OUT_OF_RANGE`
- 大写宏：`ERROR`
- 大写宏：`INT_MIN`
- 大写宏：`NFC`
- 大写宏：`NFD`
- 大写宏：`NFKC`
- 大写宏：`NFKD`
- 大写宏：`PG_FUNCTION_ARGS`
- 大写宏：`PG_GETARG_TEXT_PP`
- 大写宏：`PG_RETURN_NULL`
- 大写宏：`PG_UTF8`
- 大写宏：`SET_VARSIZE`
- 大写宏：`UAX`
- 大写宏：`UNICODE_NFC`
- 大写宏：`UNICODE_NFD`
- 大写宏：`UNICODE_NFKC`
- 大写宏：`UNICODE_NFKD`
- 大写宏：`UTF`
- 大写宏：`UTF8`
- 大写宏：`VARDATA_ANY`
- 大写宏：`VARHDRSZ`
- 大写宏：`VARSIZE_ANY_EXHDR`
- 外部类型：`Check`
- 外部类型：`Negative`
- 外部类型：`Requires`
- 外部类型：`StringInfo`
- 外部类型：`Unicode`
- 外部类型：`UnicodeNormalizationForm`
- 外部类型：`UnicodeNormalizationQC`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-79750701bf` → 本草稿移入 `cases/defect/auto-postgres-79750701bf/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
