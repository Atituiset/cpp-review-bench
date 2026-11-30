# auto-postgres-5926769c00

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#c1dd701fb5f866fbab78dcd33b184e2fb7a4782d](https://github.com/postgres/postgres/commit/c1dd701fb5f866fbab78dcd33b184e2fb7a4782d) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #c1dd701fb5f866fbab78dcd33b184e2fb7a4782d (https://github.com/postgres/postgres/commit/c1dd701fb5f866fbab78dcd33b184e2fb7a4782d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 1（原始 PR diff 行 131；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT c1dd701fb5f866fbab78dcd33b184e2fb7a4782d Fix overflow problems in btree_gist's interval distance function. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5,6 +5,7 @@
 
 #include "btree_gist.h"
 #include "btree_utils_num.h"
+#include "common/int.h"
 #include "utils/fmgrprotos.h"
 #include "utils/rel.h"
 #include "utils/sortsupport.h"
@@ -128,11 +129,54 @@ PG_FUNCTION_INFO_V1(interval_dist);
 Datum
 interval_dist(PG_FUNCTION_ARGS)
 {
-	Datum		diff = DirectFunctionCall2(interval_mi,
-										   PG_GETARG_DATUM(0),
-										   PG_GETARG_DATUM(1));
+	Interval   *a = PG_GETARG_INTERVAL_P(0);
+	Interval   *b = PG_GETARG_INTERVAL_P(1);
+	Interval   *result = palloc_object(Interval);
+
+	/*
+	 * Treat same-sign infinities as equal, as ts_dist does, while any other
+	 * case involving an infinite input yields interval +Infinity.
+	 */
+	if (INTERVAL_NOT_FINITE(a) || INTERVAL_NOT_FINITE(b))
+	{
+		if ((INTERVAL_IS_NOBEGIN(a) && INTERVAL_IS_NOBEGIN(b)) ||
+			(INTERVAL_IS_NOEND(a) && INTERVAL_IS_NOEND(b)))
+		{
+			result->month = 0;
+			result->day = 0;
+			result->time = 0;
+		}
+		else
+			INTERVAL_NOEND(result);
+		PG_RETURN_INTERVAL_P(result);
+	}
+
+	/*
+	 * Instead of applying abs_interval(), we arrange to subtract the smaller
+	 * input from the larger one.  Otherwise we'd need a non-overflowing
+	 * version of abs_interval().
+	 */
+	if (DatumGetBool(DirectFunctionCall2(interval_lt,
+										 IntervalPGetDatum(a),
+										 IntervalPGetDatum(b))))
+	{
+		Interval   *tmp = a;
+
+		a = b;
+		b = tmp;
+	}
 
-	PG_RETURN_INTERVAL_P(abs_interval(DatumGetIntervalP(diff)));
+	/*
+	 * Do what interval_mi() would do, except report interval +Infinity rather
+	 * than throwing an out-of-range error.
+	 */
+	if (pg_sub_s32_overflow(a->month, b->month, &result->month) ||
+		pg_sub_s32_overflow(a->day, b->day, &result->day) ||
+		pg_sub_s64_overflow(a->time, b->time, &result->time) ||
+		INTERVAL_NOT_FINITE(result))
+		INTERVAL_NOEND(result);
+
+	PG_RETURN_INTERVAL_P(result);
 }
 
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`PG_FUNCTION_ARGS`
- 大写宏：`PG_GETARG_DATUM`
- 大写宏：`PG_RETURN_INTERVAL_P`
- 外部类型：`Datum`
- 外部类型：`Interval`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-5926769c00` → 本草稿移入 `cases/defect/auto-postgres-5926769c00/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
