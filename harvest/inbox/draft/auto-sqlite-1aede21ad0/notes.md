# auto-sqlite-1aede21ad0

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#59a3e7b62630ef5a8e5b5e90f3cdb23c0895ba0d](https://github.com/sqlite/sqlite/commit/59a3e7b62630ef5a8e5b5e90f3cdb23c0895ba0d) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 36 |
| 编译错误数（gcc syntax-only） | 15（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #59a3e7b62630ef5a8e5b5e90f3cdb23c0895ba0d (https://github.com/sqlite/sqlite/commit/59a3e7b62630ef5a8e5b5e90f3cdb23c0895ba0d)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 931；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 59a3e7b62630ef5a8e5b5e90f3cdb23c0895ba0d Fix to the optimization added at check-in [f0fc4e5ec334da3]: :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -883,6 +883,23 @@ void sqlite3GenerateRowDelete(
   VdbeModuleComment((v, "END: GenRowDel()"));
 }
 
+/*
+** Return true if foreign key checks for an UPDATE of pTab might scan the
+** indexes of pTab itself, after the old index entries are deleted but
+** before the new ones are inserted.  This happens if pTab has a foreign
+** key that refers to pTab.  An UPDATE must then delete every old index
+** entry, even one that it would insert again unchanged, since otherwise
+** the scan could find an entry for a row that is deleted or out of date.
+*/
+static int fkScansSelf(Parse *pParse, Table *pTab){
+  FKey *p;
+  if( (pParse->db->flags & SQLITE_ForeignKeys)==0 ) return 0;
+  for(p=sqlite3FkReferences(pTab); p; p=p->pNextTo){
+    if( p->pFrom==pTab ) return 1;
+  }
+  return 0;
+}
+
 /*
 ** This routine generates VDBE code that causes the deletion of all
 ** index entries associated with a single row of a single table, pTab
@@ -928,7 +945,8 @@ void sqlite3GenerateRowIndexDelete(
     VdbeModuleComment((v, "GenRowIdxDel for %s", pIdx->zName));
     r1 = sqlite3GenerateIndexKey(pParse, pIdx, iDataCur, 0, 1,
         &iPartIdxLabel, pPrior, r1);
-    if( pIdx->bHasExpr && aRegIdx ){
+    if( pIdx->bHasExpr && aRegIdx && !fkScansSelf(pParse, pTab) ){
+      /* An UPDATE can keep an entry that it would insert again unchanged */
       p3 = aRegIdx[i];
     }
     sqlite3VdbeAddOp3(v, OP_IdxDelete, iIdxCur+i, r1, p3);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`integer`
- 外部函数：`sqlite3ExprCodeLoadIndexColumn`
- 外部函数：`sqlite3ExprIfFalseDup`
- 外部函数：`sqlite3GetTempRange`
- 外部函数：`sqlite3ReleaseTempRange`
- 外部函数：`sqlite3VdbeAddOp3`
- 外部函数：`sqlite3VdbeDeletePriorOpcode`
- 外部函数：`sqlite3VdbeMakeLabel`
- 大写宏：`COLFLAG_VIRTUAL`
- 大写宏：`END`
- 大写宏：`INTEGER`
- 大写宏：`OUT`
- 大写宏：`REAL`
- 大写宏：`SQLITE_JUMPIFNULL`
- 大写宏：`VDBE`
- 大写宏：`XN_EXPR`
- 外部类型：`But`
- 外部类型：`Compute`
- 外部类型：`Cursor`
- 外部类型：`GenRowIdxDel`
- 外部类型：`If`
- 外部类型：`Index`
- 外部类型：`Jump`
- 外部类型：`OP_IdxDelete`
- 外部类型：`OP_MakeRecord`
- 外部类型：`OP_RealAffinity`
- 外部类型：`Parse`
- 外部类型：`Parsing`
- 外部类型：`Previously`
- 外部类型：`Put`
- 外部类型：`Register`
- 外部类型：`So`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Ticket`
- 外部类型：`Vdbe`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1aede21ad0` → 本草稿移入 `cases/defect/auto-sqlite-1aede21ad0/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
