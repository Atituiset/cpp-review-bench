# auto-postgres-904f3b3128

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#a0a236a24176cceadd82947734546404608dc375](https://github.com/postgres/postgres/commit/a0a236a24176cceadd82947734546404608dc375) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 40 |
| 编译错误数（gcc syntax-only） | 54（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a0a236a24176cceadd82947734546404608dc375 (https://github.com/postgres/postgres/commit/a0a236a24176cceadd82947734546404608dc375)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 98；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a0a236a24176cceadd82947734546404608dc375 Fix infinite loop when a GUC_REPORT value cannot be sent to the client :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -95,7 +95,8 @@ static int	pending_client_encoding = PG_SQL_ASCII;
 
 /* Internal functions */
 static char *perform_default_encoding_conversion(const char *src,
-												 int len, bool is_client_to_server);
+												 int len, bool is_client_to_server,
+												 bool noError);
 static int	cliplen(const char *str, int len, int limit);
 
 pg_noreturn
@@ -731,7 +732,7 @@ pg_any_to_server(const char *s, int len, int encoding)
 
 	/* Fast path if we can use cached conversion function */
 	if (encoding == ClientEncoding->encoding)
-		return perform_default_encoding_conversion(s, len, true);
+		return perform_default_encoding_conversion(s, len, true, false);
 
 	/* General case ... will not work outside transactions */
 	return (char *) pg_do_encoding_conversion((unsigned char *) unconstify(char *, s),
@@ -751,6 +752,35 @@ pg_server_to_client(const char *s, int len)
 	return pg_server_to_any(s, len, ClientEncoding->encoding);
 }
 
+/*
+ * Convert server encoding to client encoding, without throwing an error.
+ *
+ * Same as pg_server_to_client()/pg_server_to_any(), except that NULL is
+ * returned if the string cannot be converted.
+ */
+char *
+pg_server_to_client_noerror(const char *s, int len)
+{
+	int			encoding = ClientEncoding->encoding;
+
+	if (len <= 0)
+		return unconstify(char *, s);	/* empty string is always valid */
+
+	if (encoding == DatabaseEncoding->encoding ||
+		encoding == PG_SQL_ASCII)
+		return unconstify(char *, s);	/* assume data is valid */
+
+	if (DatabaseEncoding->encoding == PG_SQL_ASCII)
+	{
+		/* No conversion is possible, but we must validate the result */
+		if (!pg_verify_mbstr(encoding, s, len, true))
+			return NULL;
+		return unconstify(char *, s);
+	}
+
+	return perform_default_encoding_conversion(s, len, false, true);
+}
+
 /*
  * Convert server encoding to any encoding.
  *
@@ -775,7 +805,7 @@ pg_server_to_any(const char *s, int len, int encoding)
 
 	/* Fast path if we can use cached conversion function */
 	if (encoding == ClientEncoding->encoding)
-		return perform_default_encoding_conversion(s, len, false);
+		return perform_default_encoding_conversion(s, len, false, false);
 
 	/* General case ... will not work outside transactions */
 	return (char *) pg_do_encoding_conversion((unsigned char *) unconstify(char *, s),
@@ -789,12 +819,17 @@ pg_server_to_any(const char *s, int len, int encoding)
  *	this function does not access database at all, it is safe to call
  *	outside transactions.  If the conversion has not been set up by
  *	SetClientEncoding(), no conversion is performed.
+ *
+ *	If noError is true, NULL is returned instead of throwing an error if
+ *	the string cannot be converted.
  */
 static char *
 perform_default_encoding_conversion(const char *src, int len,
-									bool is_client_to_server)
+									bool is_client_to_server,
+									bool noError)
 {
 	char	   *result;
+	int			converted;
 	int			src_encoding,
 				dest_encoding;
 	FmgrInfo   *flinfo;
@@ -830,13 +865,20 @@ perform_default_encoding_conversion(const char *src, int len,
 		MemoryContextAllocHuge(CurrentMemoryContext,
 							   (Size) len * MAX_CONVERSION_GROWTH + 1);
 
-	FunctionCall6(flinfo,
-				  Int32GetDatum(src_encoding),
-				  Int32GetDatum(dest_encoding),
-				  CStringGetDatum(src),
-				  CStringGetDatum(result),
-				  Int32GetDatum(len),
-				  BoolGetDatum(false));
+	converted = DatumGetInt32(FunctionCall6(flinfo,
+											Int32GetDatum(src_encoding),
+											Int32GetDatum(dest_encoding),
+											CStringGetDatum(src),
+											CStringGetDatum(result),
+											Int32GetDatum(len),
+											BoolGetDatum(noError)));
+
+	/* Conversion was successful iff it consumed the whole input */
+	if (noError && converted != len)
+	{
+		pfree(result);
+		return NULL;
+	}
 
 	/*
 	 * Release extra space if there might be a lot --- see comments in
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`cliplen`
- 外部函数：`elog`
- 外部函数：`ereport`
- 外部函数：`errcode`
- 外部函数：`errdetail`
- 外部函数：`errmsg`
- 外部函数：`pg_encoding_to_char`
- 外部函数：`pg_verify_mbstr`
- 外部函数：`repalloc`
- 外部函数：`strlen`
- 外部函数：`unconstify`
- 大写宏：`ERRCODE_PROGRAM_LIMIT_EXCEEDED`
- 大写宏：`ERRCODE_UNDEFINED_FUNCTION`
- 大写宏：`ERROR`
- 大写宏：`MAX_CONVERSION_GROWTH`
- 大写宏：`NULL`
- 大写宏：`PG_SQL_ASCII`
- 大写宏：`SQL_ASCII`
- 外部类型：`Allocate`
- 外部类型：`ClientEncoding`
- 外部类型：`Convert`
- 外部类型：`CurrentMemoryContext`
- 外部类型：`DatabaseEncoding`
- 外部类型：`Fast`
- 外部类型：`FmgrInfo`
- 外部类型：`General`
- 外部类型：`If`
- 外部类型：`Internal`
- 外部类型：`MaxAllocHugeSize`
- 外部类型：`MaxAllocSize`
- 外部类型：`No`
- 外部类型：`Oid`
- 外部类型：`Release`
- 外部类型：`See`
- 外部类型：`Size`
- 外部类型：`String`
- 外部类型：`The`
- 外部类型：`ToClientConvProc`
- 外部类型：`ToServerConvProc`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-904f3b3128` → 本草稿移入 `cases/defect/auto-postgres-904f3b3128/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
