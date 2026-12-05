# auto-sqlite-3cd8b128f9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#107cbc8b41f546c696e2a30b86faa051f6eda3ef](https://github.com/sqlite/sqlite/commit/107cbc8b41f546c696e2a30b86faa051f6eda3ef) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 37 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #107cbc8b41f546c696e2a30b86faa051f6eda3ef (https://github.com/sqlite/sqlite/commit/107cbc8b41f546c696e2a30b86faa051f6eda3ef)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 107cbc8b41f546c696e2a30b86faa051f6eda3ef The USING column of a FULL JOIN has the affinity of the left table, but its :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2518,6 +2518,16 @@ void sqlite3SubqueryColumnTypes(
         pCol->affinity = SQLITE_AFF_FLEXNUM;
       }
     }
+    if( pCol->affinity==SQLITE_AFF_TEXT ){
+      /* Remember if the column might hold a number despite TEXT affinity,
+      ** as the USING column of a FULL JOIN can. */
+      for(pS2=pSelect; pS2; pS2=pS2->pNext){
+        if( sqlite3ExprTextMayBeNumeric(pS2->pEList->a[i].pExpr) ){
+          pCol->colFlags |= COLFLAG_NOTTEXT;
+          break;
+        }
+      }
+    }
     zType = columnType(&sNC, p, 0, 0, 0);
     if( zType==0 || pCol->affinity!=sqlite3AffinityType(zType, 0) ){
       if( pCol->affinity==SQLITE_AFF_NUMERIC
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`columnTypeImpl`
- 外部函数：`legal`
- 外部函数：`returned`
- 外部函数：`sqlite3AffinityType`
- 外部函数：`sqlite3ColumnType`
- 外部函数：`sqlite3SchemaToIndex`
- 外部函数：`t1`
- 大写宏：`CREATE`
- 大写宏：`CTE`
- 大写宏：`FROM`
- 大写宏：`INTEGER`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_AFF_FLEXNUM`
- 大写宏：`SQLITE_AFF_NUMERIC`
- 大写宏：`SQLITE_ENABLE_COLUMN_METADATA`
- 大写宏：`SQLITE_OMIT_SUBQUERY`
- 大写宏：`TABLE`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_SELECT`
- 大写宏：`XN_ROWID`
- 外部类型：`At`
- 外部类型：`Expr`
- 外部类型：`However`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Index`
- 外部类型：`Locate`
- 外部类型：`NameContext`
- 外部类型：`Return`
- 外部类型：`Select`
- 外部类型：`Since`
- 外部类型：`SrcList`
- 外部类型：`Table`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`ViewCanHaveRowid`
- 外部类型：`When`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3cd8b128f9` → 本草稿移入 `cases/defect/auto-sqlite-3cd8b128f9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
