# auto-postgres-eb16017353

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#2e66cb5bdfe61c3950a9b526c4157539c5356531](https://github.com/postgres/postgres/commit/2e66cb5bdfe61c3950a9b526c4157539c5356531) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #2e66cb5bdfe61c3950a9b526c4157539c5356531 (https://github.com/postgres/postgres/commit/2e66cb5bdfe61c3950a9b526c4157539c5356531)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 81；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 2e66cb5bdfe61c3950a9b526c4157539c5356531 Further improve btree_gist's handling of infinite and large intervals. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -6,6 +6,7 @@
 #include "btree_gist.h"
 #include "btree_utils_num.h"
 #include "common/int.h"
+#include "common/int128.h"
 #include "utils/fmgrprotos.h"
 #include "utils/rel.h"
 #include "utils/sortsupport.h"
@@ -78,13 +79,25 @@ gbt_intvkey_cmp(const void *a, const void *b, FmgrInfo *flinfo)
 static double
 intr2num(const Interval *i)
 {
-	return INTERVAL_TO_SEC(i);
+	if (INTERVAL_IS_NOEND(i))
+		return get_float8_infinity();
+	else if (INTERVAL_IS_NOBEGIN(i))
+		return -get_float8_infinity();
+	else
+		return INTERVAL_TO_SEC(i);
 }
 
 static float8
 gbt_intv_dist(const void *a, const void *b, FmgrInfo *flinfo)
 {
-	return fabs(intr2num((const Interval *) a) - intr2num((const Interval *) b));
+	double		da = intr2num((const Interval *) a);
+	double		db = intr2num((const Interval *) b);
+
+	/* Inf - Inf would yield NaN, but we want to return zero instead */
+	if (da == db)
+		return 0.0;
+	else
+		return fabs(da - db);
 }
 
 /*
@@ -167,14 +180,86 @@ interval_dist(PG_FUNCTION_ARGS)
 	}
 
 	/*
-	 * Do what interval_mi() would do, except report interval +Infinity rather
-	 * than throwing an out-of-range error.
+	 * Do what interval_mi() would do, unless that results in a field
+	 * overflow.  We must not throw an out-of-range error here.
 	 */
 	if (pg_sub_s32_overflow(a->month, b->month, &result->month) ||
 		pg_sub_s32_overflow(a->day, b->day, &result->day) ||
 		pg_sub_s64_overflow(a->time, b->time, &result->time) ||
 		INTERVAL_NOT_FINITE(result))
-		INTERVAL_NOEND(result);
+	{
+		/*
+		 * A field overflowed, but we may be able to represent the difference
+		 * in an alternate fashion.  Compute the difference in the linear form
+		 * that interval comparison uses (a month is 30 days, a day is 24
+		 * hours).  Then try to convert back to some valid interval
+		 * representation.  Return +Infinity only if there is no valid
+		 * equivalent interval.
+		 */
+		INT128		span = int64_to_int128(a->time);
+		int32		usecs;
+		int32		secs;
+		int32		days;
+		int64		months;
+
+		int128_add_int64_mul_int64(&span,
+								   a->month * INT64CONST(30) + a->day,
+								   USECS_PER_DAY);
+		int128_sub_int64(&span, b->time);
+		int128_sub_int64_mul_int64(&span,
+								   b->month * INT64CONST(30) + b->day,
+								   USECS_PER_DAY);
+		/* span cannot be negative now, since we forced a >= b */
+		int128_div_mod_int32(&span, USECS_PER_SEC, &usecs);
+		int128_div_mod_int32(&span, SECS_PER_DAY, &secs);
+		int128_div_mod_int32(&span, DAYS_PER_MONTH, &days);
+
+		/*
+		 * span is now in months, and could be large, but days, secs, and
+		 * usecs are all bounded to typical ranges.  Fill the month field
+		 * first and let any excess spill into the day and then the time
+		 * field, so that we return +Infinity only for a span beyond every
+		 * finite interval.
+		 */
+		months = int128_to_int64(span);
+		if (months <= PG_INT32_MAX)
+		{
+			result->month = (int32) months;
+			result->day = days;
+			result->time = secs * USECS_PER_SEC + usecs;
+		}
+		else
+		{
+			int64		xdays;
+			int64		xtime;
+
+			result->month = PG_INT32_MAX;
+			xdays = (months - PG_INT32_MAX) * DAYS_PER_MONTH + days;
+			if (xdays <= PG_INT32_MAX)
+			{
+				result->day = (int32) xdays;
+				result->time = secs * USECS_PER_SEC + usecs;
+			}
+			else if (pg_mul_s64_overflow(xdays - PG_INT32_MAX, USECS_PER_DAY,
+										 &xtime) ||
+					 pg_add_s64_overflow(xtime, secs * USECS_PER_SEC + usecs,
+										 &xtime))
+			{
+				/* The difference can't fit, must report +Infinity */
+				INTERVAL_NOEND(result);
+			}
+			else
+			{
+				/*
+				 * In the edge case where xtime comes out as exactly
+				 * PG_INT64_MAX, we'll be setting result to +Infinity here,
+				 * but that's fine.  There are no larger finite intervals.
+				 */
+				result->day = PG_INT32_MAX;
+				result->time = xtime;
+			}
+		}
+	}
 
 	PG_RETURN_INTERVAL_P(result);
 }
@@ -317,7 +402,7 @@ gbt_intv_penalty(PG_FUNCTION_ARGS)
 	inew[0] = intr2num(&newentry->lower);
 	inew[1] = intr2num(&newentry->up
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fabs`
- 外部函数：`interval_mi`
- 外部函数：`penalty_num`
- 外部函数：`pg_sub_s32_overflow`
- 外部函数：`pg_sub_s64_overflow`
- 大写宏：`INTERVAL_NOEND`
- 大写宏：`INTERVAL_NOT_FINITE`
- 大写宏：`INTERVAL_TO_SEC`
- 大写宏：`PG_RETURN_INTERVAL_P`
- 大写宏：`PG_RETURN_POINTER`
- 外部类型：`Do`
- 外部类型：`FmgrInfo`
- 外部类型：`Infinity`
- 外部类型：`Interval`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-eb16017353` → 本草稿移入 `cases/defect/auto-postgres-eb16017353/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
