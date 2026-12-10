# auto-postgres-92c8029ca9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#bcc3fe494cf75c2793d772fbb47c1d986e15164d](https://github.com/postgres/postgres/commit/bcc3fe494cf75c2793d772fbb47c1d986e15164d) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 4（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bcc3fe494cf75c2793d772fbb47c1d986e15164d (https://github.com/postgres/postgres/commit/bcc3fe494cf75c2793d772fbb47c1d986e15164d)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 1569；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bcc3fe494cf75c2793d772fbb47c1d986e15164d Fix ownership and privilege handling for conflict log tables. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1566,8 +1566,20 @@ heap_create_with_catalog(const char *relname,
 			case RELKIND_MATVIEW:
 			case RELKIND_FOREIGN_TABLE:
 			case RELKIND_PARTITIONED_TABLE:
-				relacl = get_user_default_acl(OBJECT_TABLE, ownerid,
-											  relnamespace);
+
+				/*
+				 * During binary upgrade, a conflict log table is created as
+				 * an independent relation with use_user_acl set, rather than
+				 * by create_conflict_log_table().  Ignore default ACLs here,
+				 * as that function does, so that the restored table does not
+				 * inherit unintended default privileges (e.g., from
+				 * template0).
+				 */
+				if (IsConflictLogTableNamespace(relnamespace))
+					relacl = NULL;
+				else
+					relacl = get_user_default_acl(OBJECT_TABLE, ownerid,
+												  relnamespace);
 				break;
 			case RELKIND_SEQUENCE:
 				relacl = get_user_default_acl(OBJECT_SEQUENCE, ownerid,
@@ -1734,17 +1746,18 @@ heap_create_with_catalog(const char *relname,
 	 * dependencies for any roles mentioned in the default ACL.
 	 *
 	 * For composite types, these dependencies are tracked for the pg_type
-	 * entry, so we needn't record them here.  Likewise, TOAST tables don't
-	 * need a namespace dependency (they live in a pinned namespace) nor an
-	 * owner dependency (they depend indirectly through the parent table), nor
-	 * should they have any ACL entries.  The same applies for extension
-	 * dependencies.
+	 * entry, so we needn't record them here.  Likewise, TOAST tables and
+	 * conflict log tables don't need a namespace dependency (they live in
+	 * pinned namespaces) nor an owner dependency (they depend indirectly
+	 * through the parent table or owning subscription), nor should they have
+	 * any initial ACL entries.  The same applies for extension dependencies.
 	 *
 	 * Also, skip this in bootstrap mode, since we don't make dependencies
 	 * while bootstrapping.
 	 */
 	if (relkind != RELKIND_COMPOSITE_TYPE &&
 		relkind != RELKIND_TOASTVALUE &&
+		!IsConflictLogTableNamespace(relnamespace) &&
 		!IsBootstrapProcessingMode())
 	{
 		ObjectAddress myself,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`dependency`
- 大写宏：`ACL`
- 大写宏：`OBJECT_SEQUENCE`
- 大写宏：`OBJECT_TABLE`
- 大写宏：`RELKIND_COMPOSITE_TYPE`
- 大写宏：`RELKIND_FOREIGN_TABLE`
- 大写宏：`RELKIND_MATVIEW`
- 大写宏：`RELKIND_PARTITIONED_TABLE`
- 大写宏：`RELKIND_SEQUENCE`
- 大写宏：`RELKIND_TOASTVALUE`
- 大写宏：`TOAST`
- 外部类型：`Also`
- 外部类型：`For`
- 外部类型：`Likewise`
- 外部类型：`ObjectAddress`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-92c8029ca9` → 本草稿移入 `cases/defect/auto-postgres-92c8029ca9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
