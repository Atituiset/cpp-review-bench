# auto-sqlite-d431150b53

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e886c70c579e9dbd33339dd80e9cf192d76c4681](https://github.com/sqlite/sqlite/commit/e886c70c579e9dbd33339dd80e9cf192d76c4681) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e886c70c579e9dbd33339dd80e9cf192d76c4681 (https://github.com/sqlite/sqlite/commit/e886c70c579e9dbd33339dd80e9cf192d76c4681)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e886c70c579e9dbd33339dd80e9cf192d76c4681 When an aggregate query reads a column under a COLLATE operator from an  :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -184,6 +184,7 @@ int sqlite3ExprTextMayBeNumeric(const Expr *pExpr){
    || (pExpr->op==TK_AGG_COLUMN && pExpr->y.pTab!=0)
   ){
     assert( ExprUseYTab(pExpr) && pExpr->y.pTab!=0 );
+    assert( pExpr->iColumn<pExpr->y.pTab->nCol );
     /* A rowid is numeric, so sqlite3ExprDataType() has already returned. */
     if( ALWAYS(pExpr->iColumn>=0)
      && (pExpr->y.pTab->aCol[pExpr->iColumn].colFlags & COLFLAG_NOTTEXT)!=0
@@ -299,6 +300,7 @@ CollSeq *sqlite3ExprCollSeq(Parse *pParse, const Expr *pExpr){
       int j;
       assert( ExprUseYTab(p) );
       assert( p->y.pTab!=0 );
+      assert( p->iColumn<p->y.pTab->nCol );
       if( (j = p->iColumn)>=0 ){
         const char *zColl = sqlite3ColumnColl(&p->y.pTab->aCol[j]);
         pColl = sqlite3FindCollSeq(db, ENC(db), zColl, 0);
@@ -4869,6 +4871,7 @@ void sqlite3ExprCodeGetColumnOfTable(
   assert( v!=0 );
   assert( pTab!=0 );
   assert( iCol!=XN_EXPR );
+  assert( iCol<pTab->nCol );
   if( iCol<0 || iCol==pTab->iPKey ){
     sqlite3VdbeAddOp2(v, OP_Rowid, iTabCur, regOut);
     VdbeComment((v, "%s.rowid", pTab->zName));
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3ColumnColl`
- 外部函数：`sqlite3ExprDataType`
- 外部函数：`sqlite3FindCollSeq`
- 外部函数：`sqlite3VdbeAddOp2`
- 大写宏：`ALWAYS`
- 大写宏：`COLFLAG_NOTTEXT`
- 大写宏：`ENC`
- 大写宏：`TK_AGG_COLUMN`
- 大写宏：`XN_EXPR`
- 外部类型：`OP_Rowid`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d431150b53` → 本草稿移入 `cases/defect/auto-sqlite-d431150b53/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
