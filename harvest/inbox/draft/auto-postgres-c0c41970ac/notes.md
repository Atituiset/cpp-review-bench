# auto-postgres-c0c41970ac

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#b2cf8349454135cd6d24cf2c8671d24cde7af8bf](https://github.com/postgres/postgres/commit/b2cf8349454135cd6d24cf2c8671d24cde7af8bf) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 44 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b2cf8349454135cd6d24cf2c8671d24cde7af8bf (https://github.com/postgres/postgres/commit/b2cf8349454135cd6d24cf2c8671d24cde7af8bf)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 949；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b2cf8349454135cd6d24cf2c8671d24cde7af8bf Fix rare -Wcast-qual warning :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -946,7 +946,9 @@ AddNewAttributeTuples(Oid new_rel_oid,
 	{
 		TupleDesc	td;
 
-		td = CreateTupleDesc(lengthof(SysAtt), (FormData_pg_attribute **) &SysAtt);
+		td = CreateTupleDesc(lengthof(SysAtt),
+							 unconstify(FormData_pg_attribute **,
+										unconstify_pointee(const FormData_pg_attribute *, SysAtt)));
 
 		InsertPgAttributeTuples(rel, td, new_rel_oid, NULL, indstate);
 		FreeTupleDesc(td);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`lengthof`
- 外部函数：`memset`
- 外部函数：`palloc_array`
- 外部函数：`pfree`
- 大写宏：`MAX_CATALOG_MULTI_INSERT_BYTES`
- 大写宏：`NULL`
- 外部类型：`Anum_pg_attribute_attacl`
- 外部类型：`Anum_pg_attribute_attalign`
- 外部类型：`Anum_pg_attribute_attbyval`
- 外部类型：`Anum_pg_attribute_attcollation`
- 外部类型：`Anum_pg_attribute_attcompression`
- 外部类型：`Anum_pg_attribute_attfdwoptions`
- 外部类型：`Anum_pg_attribute_attgenerated`
- 外部类型：`Anum_pg_attribute_atthasdef`
- 外部类型：`Anum_pg_attribute_atthasmissing`
- 外部类型：`Anum_pg_attribute_attidentity`
- 外部类型：`Anum_pg_attribute_attinhcount`
- 外部类型：`Anum_pg_attribute_attisdropped`
- 外部类型：`Anum_pg_attribute_attislocal`
- 外部类型：`Anum_pg_attribute_attlen`
- 外部类型：`Anum_pg_attribute_attmissingval`
- 外部类型：`Anum_pg_attribute_attname`
- 外部类型：`Anum_pg_attribute_attndims`
- 外部类型：`Anum_pg_attribute_attnotnull`
- 外部类型：`Anum_pg_attribute_attnum`
- 外部类型：`Anum_pg_attribute_attoptions`
- 外部类型：`Anum_pg_attribute_attrelid`
- 外部类型：`Anum_pg_attribute_attstattarget`
- 外部类型：`Anum_pg_attribute_attstorage`
- 外部类型：`Anum_pg_attribute_atttypid`
- 外部类型：`Anum_pg_attribute_atttypmod`
- 外部类型：`Anum_pg_attribute_attversion`
- 外部类型：`CatalogIndexState`
- 外部类型：`FormData_pg_attribute`
- 外部类型：`FormExtraData_pg_attribute`
- 外部类型：`Form_pg_attribute`
- 外部类型：`If`
- 外部类型：`Initialize`
- 外部类型：`InvalidOid`
- 外部类型：`Oid`
- 外部类型：`Relation`
- 外部类型：`SysAtt`
- 外部类型：`TTSOpsHeapTuple`
- 外部类型：`The`
- 外部类型：`TupleDesc`
- 外部类型：`TupleTableSlot`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-c0c41970ac` → 本草稿移入 `cases/defect/auto-postgres-c0c41970ac/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
