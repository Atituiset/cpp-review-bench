# auto-postgres-a258ff32cd

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#1afc18a28eb9ca80d1fcfb96a9d7d18aa1f32371](https://github.com/postgres/postgres/commit/1afc18a28eb9ca80d1fcfb96a9d7d18aa1f32371) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-17 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 167 |
| 编译错误数（gcc syntax-only） | 8（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1afc18a28eb9ca80d1fcfb96a9d7d18aa1f32371 (https://github.com/postgres/postgres/commit/1afc18a28eb9ca80d1fcfb96a9d7d18aa1f32371)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1afc18a28eb9ca80d1fcfb96a9d7d18aa1f32371 pg_dump: Fix performance regression in dependency sorting. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -168,6 +168,10 @@ static bool TopoSort(DumpableObject **objs,
 					 DumpableObject **ordering,
 					 int *nOrdering);
 static void findDependencyLoops(DumpableObject **objs, int nObjs, int totObjs);
+static bool repairBoundaryLoops(DumpableObject *boundaryobj,
+								bool *processed,
+								DumpId *searchFailed,
+								DumpableObject **workspace);
 static int	findLoop(DumpableObject *obj,
 					 DumpId startPoint,
 					 bool *processed,
@@ -791,6 +795,9 @@ TopoSort(DumpableObject **objs,
  * repair the first might have repaired the other as well.  (If not,
  * we'll fix it on the next go-round.)
  *
+ * Loops that pass through the section boundary objects are an exception,
+ * since all such loops overlap at a boundary.  See repairBoundaryLoops().
+ *
  * objs[] lists the objects TopoSort couldn't sort
  * nObjs is the number of such objects
  * totObjs is the total number of objects in the universe
@@ -831,6 +838,23 @@ findDependencyLoops(DumpableObject **objs, int nObjs, int totObjs)
 	workspace = pg_malloc_array(DumpableObject *, totObjs);
 	fixedloop = false;
 
+	/*
+	 * First, repair the loops that pass through the section boundaries.  This
+	 * also marks the boundaries as processed, which is important for speed
+	 * because most other objects can be reached from them.
+	 */
+	for (i = 0; i < nObjs; i++)
+	{
+		DumpableObject *obj = objs[i];
+
+		if (obj->objType == DO_PRE_DATA_BOUNDARY ||
+			obj->objType == DO_POST_DATA_BOUNDARY)
+		{
+			if (repairBoundaryLoops(obj, processed, searchFailed, workspace))
+				fixedloop = true;
+		}
+	}
+
 	for (i = 0; i < nObjs; i++)
 	{
 		DumpableObject *obj = objs[i];
@@ -874,6 +898,97 @@ findDependencyLoops(DumpableObject **objs, int nObjs, int totObjs)
 	pg_free(processed);
 }
 
+/*
+ * repairBoundaryLoops - find and repair the loops that pass through the
+ *		given section boundary object
+ *
+ * All such loops have the boundary in common, so the usual practice of
+ * repairing only the first of any overlapping loops would limit us to one of
+ * them per call.  That is stricter than necessary here.  A repair doesn't
+ * change a boundary object except to remove one of its dependencies, and we
+ * search again after each repair, so we won't find a loop that an earlier
+ * repair already fixed.  We therefore keep going until there are no more
+ * loops to find through the boundary.  Note that we still repair only the
+ * first of any loops that overlap somewhere besides a boundary.
+ *
+ * processed[], searchFailed[], and workspace[] are as described in
+ * findDependencyLoops().  On return, the boundary is marked as processed.
+ * Returns true if we repaired at least one loop.
+ */
+static bool
+repairBoundaryLoops(DumpableObject *boundaryobj,
+					bool *processed,
+					DumpId *searchFailed,
+					DumpableObject **workspace)
+{
+	bool		fixedloop = false;
+	int			i = 0;
+
+	/*
+	 * Any loop through the boundary must begin with one of its dependencies,
+	 * so search from each of those in turn for a path back to the boundary.
+	 */
+	while (i < boundaryobj->nDeps)
+	{
+		DumpId		nextid = boundaryobj->dependencies[i];
+		DumpableObject *nextobj = findObjectByDumpId(nextid);
+		int			looplen;
+		int			j;
+
+		if (!nextobj)
+		{
+			i++;
+			continue;			/* ignore dependencies on undumped objects */
+		}
+
+		/*
+		 * Note that the searchFailed[] entries from earlier iterations remain
+		 * valid even though the repairs in between change dependencies.
+		 * Removing a dependency can't create a path back to the boundary, and
+		 * a repair only adds dependencies to loop members that we mark as
+		 * processed below.
+		 */
+		workspace[0] = boundaryobj;
+		looplen = findLoop(nextobj,
+						   boundaryobj->dumpId,
+						   processed,
+						   searchFailed,
+						   workspace,
+						   1);
+
+		if (looplen > 0)
+		{
+			/* Found a loop, repair it */
+			repairDependencyLoop(workspace, looplen);
+			fixedloop = true;
+
+			/*
+			 * Mark loop members as processed, except f
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`addObjectDependency`
- 外部函数：`findDependencyLoops`
- 外部函数：`findObjectByDumpId`
- 外部函数：`getMaxDumpId`
- 外部函数：`pg_fatal`
- 外部函数：`pg_free`
- 外部函数：`pg_malloc0_array`
- 外部函数：`pg_malloc_array`
- 外部函数：`removeObjectDependency`
- 外部函数：`repairDependencyLoop`
- 外部函数：`repairViewRuleMultiLoop`
- 外部函数：`type`
- 大写宏：`DUMP_COMPONENT_DEFINITION`
- 外部类型：`DumpId`
- 外部类型：`DumpableObject`
- 外部类型：`Found`
- 外部类型：`If`
- 外部类型：`Mark`
- 外部类型：`Okay`
- 外部类型：`Recurse`
- 外部类型：`Recursively`
- 外部类型：`Reject`
- 外部类型：`Remember`
- 外部类型：`See`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`TopoSort`
- 外部类型：`TypeInfo`
- 外部类型：`Using`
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

1. 完成上面检查清单后评论 `/case accept auto-postgres-a258ff32cd` → 本草稿移入 `cases/defect/auto-postgres-a258ff32cd/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
