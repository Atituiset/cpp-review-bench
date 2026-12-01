# auto-postgres-f626159074

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#458c77d74d2bab2014e97f01df19dc805dc7b42a](https://github.com/postgres/postgres/commit/458c77d74d2bab2014e97f01df19dc805dc7b42a) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 318 |
| 编译错误数（gcc syntax-only） | 140（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #458c77d74d2bab2014e97f01df19dc805dc7b42a (https://github.com/postgres/postgres/commit/458c77d74d2bab2014e97f01df19dc805dc7b42a)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 143；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 458c77d74d2bab2014e97f01df19dc805dc7b42a pg_dump: Only gather data for sequences to be dumped. :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -140,7 +140,7 @@ typedef struct
 	int64		cache;			/* cache size */
 	int64		last_value;		/* last value of sequence */
 	bool		is_called;		/* whether nextval advances before returning */
-	bool		null_seqtuple;	/* did pg_get_sequence_data return nulls? */
+	bool		null_seqtuple;	/* did we get nulls for the sequence data? */
 } SequenceItem;
 
 typedef enum OidOptions
@@ -316,7 +316,7 @@ static void dumpTable(Archive *fout, const TableInfo *tbinfo);
 static void dumpTableSchema(Archive *fout, const TableInfo *tbinfo);
 static void dumpTableAttach(Archive *fout, const TableAttachInfo *attachinfo);
 static void dumpAttrDef(Archive *fout, const AttrDefInfo *adinfo);
-static void collectSequences(Archive *fout);
+static void collectSequences(Archive *fout, TableInfo *tblinfo, int numTables);
 static void dumpSequence(Archive *fout, const TableInfo *tbinfo);
 static void dumpSequenceData(Archive *fout, const TableDataInfo *tdinfo);
 static void dumpIndex(Archive *fout, const IndxInfo *indxinfo);
@@ -1175,7 +1175,7 @@ main(int argc, char **argv)
 		collectBinaryUpgradeClassOids(fout);
 
 	/* Collect sequence information. */
-	collectSequences(fout);
+	collectSequences(fout, tblinfo, numTables);
 
 	/* Lastly, create dummy objects to represent the section boundaries */
 	boundaryObjs = createBoundaryObjects();
@@ -19263,37 +19263,70 @@ SequenceItemCmp(const void *p1, const void *p2)
  *
  * Construct a table of sequence information.  This table is sorted by OID for
  * speed in lookup.
+ *
+ * NB: This must be called after all TableDataInfo objects have been created,
+ * since we only gather the data for sequences that have one.
  */
 static void
-collectSequences(Archive *fout)
+collectSequences(Archive *fout, TableInfo *tblinfo, int numTables)
 {
+	PQExpBuffer query = createPQExpBuffer();
 	PGresult   *res;
-	const char *query;
 
 	/*
 	 * Since version 18, we can gather the sequence data in this query with
 	 * pg_get_sequence_data(), but we only do so for non-schema-only dumps.
 	 */
 	if (fout->remoteVersion < 180000 ||
 		(!fout->dopt->dumpData && !fout->dopt->sequence_data))
-		query = "SELECT seqrelid, format_type(seqtypid, NULL), "
-			"seqstart, seqincrement, "
-			"seqmax, seqmin, "
-			"seqcache, seqcycle, "
-			"NULL, 'f' "
-			"FROM pg_catalog.pg_sequence "
-			"ORDER BY seqrelid";
+		appendPQExpBufferStr(query,
+							 "SELECT seqrelid, format_type(seqtypid, NULL), "
+							 "seqstart, seqincrement, "
+							 "seqmax, seqmin, "
+							 "seqcache, seqcycle, "
+							 "NULL, 'f' "
+							 "FROM pg_catalog.pg_sequence "
+							 "ORDER BY seqrelid");
 	else
-		query = "SELECT seqrelid, format_type(seqtypid, NULL), "
-			"seqstart, seqincrement, "
-			"seqmax, seqmin, "
-			"seqcache, seqcycle, "
-			"last_value, is_called "
-			"FROM pg_catalog.pg_sequence, "
-			"pg_get_sequence_data(seqrelid) "
-			"ORDER BY seqrelid;";
+	{
+		PQExpBuffer seqoids = createPQExpBuffer();
 
-	res = ExecuteSqlQuery(fout, query, PGRES_TUPLES_OK);
+		/*
+		 * pg_get_sequence_data() must open, lock, and read each sequence, so
+		 * we only call it for the sequences whose data will be dumped.
+		 */
+		appendPQExpBufferChar(seqoids, '{');
+		for (int i = 0; i < numTables; i++)
+		{
+			TableInfo  *tbinfo = &tblinfo[i];
+
+			if (tbinfo->relkind != RELKIND_SEQUENCE || tbinfo->dataObj == NULL)
+				continue;
+
+			if (seqoids->len > 1)	/* do we have more than the '{'? */
+				appendPQExpBufferChar(seqoids, ',');
+			appendPQExpBuffer(seqoids, "%u", tbinfo->dobj.catId.oid);
+		}
+		appendPQExpBufferChar(seqoids, '}');
+
+		appendPQExpBuffer(query,
+						  "SELECT seqrelid, format_type(seqtypid, NULL), "
+						  "seqstart, seqincrement, "
+						  "seqmax, seqmin, "
+						  "seqcache, seqcycle, "
+						  "last_value, is_called "
+						  "FROM pg_catalog.pg_sequence "
+						  "LEFT JOIN (SELECT seqoid, last_value, is_called "
+						  "FROM unnest('%s'::pg_catalog.oid[]) AS src(seqoid), "
+						  "pg_get_sequence_data(seqoid)) d "
+					
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendPQExpBuffer`
- 外部函数：`appendPQExpBufferStr`
- 外部函数：`binary_upgrade_set_next_pg_type_oid`
- 外部函数：`class`
- 外部函数：`collectBinaryUpgradeClassOids`
- 外部函数：`collectSequences`
- 外部函数：`createBoundaryObjects`
- 外部函数：`createPQExpBuffer`
- 外部函数：`destroyPQExpBuffer`
- 外部函数：`dumpAttrDef`
- 外部函数：`dumpIndex`
- 外部函数：`dumpSequence`
- 外部函数：`dumpSequenceData`
- 外部函数：`dumpTableAttach`
- 外部函数：`dumpTableSchema`
- 外部函数：`findTypeByOid`
- 外部函数：`fmtId`
- 外部函数：`fmtQualifiedDumpable`
- 外部函数：`fmtQualifiedId`
- 外部函数：`pg_free`
- 外部函数：`pg_strdup`
- 外部函数：`printfPQExpBuffer`
- 外部函数：`subobject`
- 大写宏：`AND`
- 大写宏：`DEPENDS`
- 大写宏：`EXISTS`
- 大写宏：`EXTENSION`
- 大写宏：`FROM`
- 大写宏：`OID`
- 大写宏：`PGRES_TUPLES_OK`
- 大写宏：`SELECT`
- 大写宏：`SEQTYPE_BIGINT`
- 大写宏：`SEQTYPE_INTEGER`
- 大写宏：`SEQTYPE_SMALLINT`
- 大写宏：`WHERE`
- 外部类型：`Archive`
- 外部类型：`AttrDefInfo`
- 外部类型：`BinaryUpgradeClassOidItem`
- 外部类型：`Collect`
- 外部类型：`CommentItem`
- 外部类型：`DumpableObject`
- 外部类型：`FirstNormalObjectId`
- 外部类型：`For`
- 外部类型：`If`
- 外部类型：`IndxInfo`
- 外部类型：`InvalidOid`
- 外部类型：`Lastly`
- 外部类型：`Note`
- 外部类型：`Oid`
- 外部类型：`PGresult`
- 外部类型：`PQExpBuffer`
- 外部类型：`RelFileNumber`
- 外部类型：`SecLabelItem`
- 外部类型：`SequenceItem`
- 外部类型：`TableAttachInfo`
- 外部类型：`TableDataInfo`
- 外部类型：`TableInfo`
- 外部类型：`This`
- 外部类型：`TypeInfo`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-f626159074` → 本草稿移入 `cases/defect/auto-postgres-f626159074/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
