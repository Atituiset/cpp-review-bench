# auto-sqlite-c3bdc87b0c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#428511752d847117e03b3105075330d95a39d8fb](https://github.com/sqlite/sqlite/commit/428511752d847117e03b3105075330d95a39d8fb) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 155 |
| 编译错误数（gcc syntax-only） | 387（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #428511752d847117e03b3105075330d95a39d8fb (https://github.com/sqlite/sqlite/commit/428511752d847117e03b3105075330d95a39d8fb)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 13166；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 428511752d847117e03b3105075330d95a39d8fb Add an xShadowName method to the vec1 virtual table. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -12765,6 +12765,21 @@ static int vec1IntegrityMethod(
   return rc;
 }
 
+/*
+** xShadowName method. Return true if zName is the suffix (the part following
+** the "_") of the name of a shadow table used by vec1, or false otherwise.
+*/
+static int vec1ShadowNameMethod(const char *zName){
+  static const char *azName[] = {
+    "base", "config", "idx", "meta", "model"
+  };
+  unsigned int i;
+  for(i=0; i<sizeof(azName)/sizeof(azName[0]); i++){
+    if( sqlite3_stricmp(zName, azName[i])==0 ) return 1;
+  }
+  return 0;
+}
+
 /*************************************************************************
 ** Start of vec1_cat virtual table.
 */
@@ -13163,7 +13178,7 @@ static int initExtension(
     vec1SavepointMethod,  /* xSavepoint */
     vec1ReleaseMethod,    /* xRelease */
     vec1RollbackToMethod, /* xRollbackTo */
-    0,                    /* xShadowName */
+    vec1ShadowNameMethod, /* xShadowName */
     vec1IntegrityMethod   /* xIntegrity */
   };
   
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_mm256_castps256_ps128`
- 外部函数：`_mm256_extractf128_ps`
- 外部函数：`_mm256_fmadd_ps`
- 外部函数：`_mm256_loadu_ps`
- 外部函数：`_mm256_set1_ps`
- 外部函数：`_mm256_setzero_ps`
- 外部函数：`_mm256_storeu_ps`
- 外部函数：`_mm256_sub_ps`
- 外部函数：`_mm_add_ps`
- 外部函数：`_mm_cvtss_f32`
- 外部函数：`_mm_hadd_ps`
- 外部函数：`assert`
- 外部函数：`count`
- 外部函数：`defined`
- 外部函数：`elements`
- 外部函数：`length`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`min`
- 外部函数：`size_of_array`
- 外部函数：`sqlite3_bind_blob`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_int64`
- 外部函数：`sqlite3_bind_null`
- 外部函数：`sqlite3_blob_bytes`
- 外部函数：`sqlite3_blob_close`
- 外部函数：`sqlite3_blob_open`
- 外部函数：`sqlite3_blob_read`
- 外部函数：`sqlite3_column_blob`
- 外部函数：`sqlite3_column_bytes`
- 外部函数：`sqlite3_column_int`
- 外部函数：`sqlite3_column_int64`
- 外部函数：`sqlite3_column_value`
- 外部函数：`sqlite3_errmsg`
- 外部函数：`sqlite3_finalize`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_last_insert_rowid`
- 外部函数：`sqlite3_malloc`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_realloc64`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_set_last_insert_rowid`
- 外部函数：`sqlite3_value_blob`
- 外部函数：`sqlite3_value_bytes`
- 外部函数：`sqlite3_value_double`
- 外部函数：`sqlite3_value_int64`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_value_type`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`sqrt`
- 外部函数：`sum`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vaddvq_f32`
- 外部函数：`vdupq_n_f32`
- 外部函数：`vec1ModelFreeTCent`
- 外部函数：`vec1PutU64`
- 外部函数：`vec1WriteMetaBlob`
- 外部函数：`vfmaq_f32`
- 外部函数：`vld1q_f32`
- 外部函数：`vmlaq_f32`
- 外部函数：`vst1q_f32`
- 外部函数：`vsubq_f32`
- 大写宏：`AND`
- 大写宏：`BETWEEN`
- 大写宏：`CONFLICT`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`GENERIC`
- 大写宏：`HUGE_VAL`
- 大写宏：`INSERT`
- 大写宏：`INTO`
- 大写宏：`LIMIT`
- 大写宏：`OPQ`
- 大写宏：`ORDER`
- 大写宏：`OUT`
- 大写宏：`REPLACE`
- 大写宏：`RETURNING`
- 大写宏：`ROLLBACK`
- 大写宏：`SELECT`
- 大写宏：`SET`
- 大写宏：`SQLITE_BLOB`
- 大写宏：`SQLITE_CORRUPT_VTAB`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_FLOAT`
- 大写宏：`SQLITE_INTEGER`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_STATIC`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SWAP`
- 大写宏：`UPDATE`
- 大写宏：`VALUES`
- 大写宏：`VEC1_MAX_BUCKET`
- 大写宏：`VEC1_META_HASNULL`
- 大写宏：`VEC1_MULTIMATCH_NCENT`
- 大写宏：`WHERE`
- 大写宏：`WHT`
- 外部类型：`Advance`
- 外部类型：`Allocate`
- 外部类型：`Bucket`
- 外部类型：`Buffer`
- 外部类型：`Calculate`
- 外部类型：`Centroid`
- 外部类型：`Check`
- 外部类型：`Code`
- 外部类型：`Codebook`
- 外部类型：`Create`
- 外部类型：`Discard`
- 外部类型：`Distance`
- 外部类型：`Drop`
- 外部类型：`Each`
- 外部类型：`Encode`
- 外部类型：`Encoded`
- 外部类型：`Entry`
- 外部类型：`Error`
- 外部类型：`Expected`
- 外部类型：`For`
- 外部类型：`Id`
- 外部类型：`If`
- 外部类型：`Index`
- 外部类型：`Input`
- 外部类型：`It`
- 外部类型：`Load`
- 外部类型：`Model`
- 外部类型：`Number`
- 外部类型：`Populate`
- 外部类型：`Process`
- 外部类型：`Read`
- 外部类型：`Same`
- 外部类型：`Set`
- 外部类型：`Size`
- 外部类型：`So`
- 外部类型：`Space`
- 外部类型：`Start`
- 外部类型：`Store`
- 外部类型：`Sum`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`Transformed`
- 外部类型：`Transpose`
- 外部类型：`True`
- 外部类型：`Used`
- 外部类型：`Vec1`
- 外部类型：`Vec1Buffer`
- 外部类型：`Vec1ListBuilder`
- 外部类型：`Vec1MetaBuilder`
- 外部类型：`Vec1MetaValue`
- 外部类型：`Vec1Model`
- 外部类型：`Vec1ModelHeader`
- 外部类型：`Vec1Tab`
- 外部类型：`Vec1Writer`
- 外部类型：`Vector`
- 外部类型：`float32x4_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-c3bdc87b0c` → 本草稿移入 `cases/defect/auto-sqlite-c3bdc87b0c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
