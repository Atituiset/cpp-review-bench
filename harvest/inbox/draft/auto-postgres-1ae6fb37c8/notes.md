# auto-postgres-1ae6fb37c8

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#1cf0bd0a829ff17d91c57f241a69d70464e80170](https://github.com/postgres/postgres/commit/1cf0bd0a829ff17d91c57f241a69d70464e80170) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 31（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1cf0bd0a829ff17d91c57f241a69d70464e80170 (https://github.com/postgres/postgres/commit/1cf0bd0a829ff17d91c57f241a69d70464e80170)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2503；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1cf0bd0a829ff17d91c57f241a69d70464e80170 Free the tuple fetched for BEFORE/INSTEAD OF row triggers :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2500,7 +2500,7 @@ ExecBRInsertTriggers(EState *estate, ResultRelInfo *relinfo,
 {
 	TriggerDesc *trigdesc = relinfo->ri_TrigDesc;
 	HeapTuple	newtuple = NULL;
-	bool		should_free;
+	bool		should_free = false;
 	TriggerData LocTriggerData = {0};
 	int			i;
 
@@ -2569,6 +2569,10 @@ ExecBRInsertTriggers(EState *estate, ResultRelInfo *relinfo,
 		}
 	}
 
+	/* Free our copy of the tuple, if the last trigger handed it back. */
+	if (newtuple != NULL && should_free)
+		heap_freetuple(newtuple);
+
 	return true;
 }
 
@@ -2606,7 +2610,7 @@ ExecIRInsertTriggers(EState *estate, ResultRelInfo *relinfo,
 {
 	TriggerDesc *trigdesc = relinfo->ri_TrigDesc;
 	HeapTuple	newtuple = NULL;
-	bool		should_free;
+	bool		should_free = false;
 	TriggerData LocTriggerData = {0};
 	int			i;
 
@@ -2658,6 +2662,10 @@ ExecIRInsertTriggers(EState *estate, ResultRelInfo *relinfo,
 		}
 	}
 
+	/* Free our copy of the tuple, if the last trigger handed it back. */
+	if (newtuple != NULL && should_free)
+		heap_freetuple(newtuple);
+
 	return true;
 }
 
@@ -3160,6 +3168,10 @@ ExecBRUpdateTriggers(EState *estate, EPQState *epqstate,
 			newtuple = NULL;
 		}
 	}
+
+	/* Free our copy of the new tuple, if the last trigger handed it back. */
+	if (newtuple != NULL && should_free_new)
+		heap_freetuple(newtuple);
 	if (should_free_trig)
 		heap_freetuple(trigtuple);
 
@@ -3255,7 +3267,7 @@ ExecIRUpdateTriggers(EState *estate, ResultRelInfo *relinfo,
 	TriggerDesc *trigdesc = relinfo->ri_TrigDesc;
 	TupleTableSlot *oldslot = ExecGetTriggerOldSlot(estate, relinfo);
 	HeapTuple	newtuple = NULL;
-	bool		should_free;
+	bool		should_free = false;
 	TriggerData LocTriggerData = {0};
 	int			i;
 
@@ -3297,6 +3309,8 @@ ExecIRUpdateTriggers(EState *estate, ResultRelInfo *relinfo,
 									   GetPerTupleMemoryContext(estate));
 		if (newtuple == NULL)
 		{
+			if (should_free)
+				heap_freetuple(oldtuple);
 			return false;		/* "do nothing" */
 		}
 		else if (newtuple != oldtuple)
@@ -3311,6 +3325,10 @@ ExecIRUpdateTriggers(EState *estate, ResultRelInfo *relinfo,
 		}
 	}
 
+	/* Free our copy of the new tuple, if the last trigger handed it back. */
+	if (newtuple != NULL && should_free)
+		heap_freetuple(newtuple);
+
 	return true;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`heap_freetuple`
- 大写宏：`NULL`
- 外部类型：`HeapTuple`
- 外部类型：`LocTriggerData`
- 外部类型：`TriggerData`
- 外部类型：`TriggerDesc`
- 外部类型：`TupleTableSlot`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-1ae6fb37c8` → 本草稿移入 `cases/defect/auto-postgres-1ae6fb37c8/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
