# auto-sqlite-dffff90303

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e82aba8598536936931c6072ea692ab6db28b133](https://github.com/sqlite/sqlite/commit/e82aba8598536936931c6072ea692ab6db28b133) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 48 |
| 编译错误数（gcc syntax-only） | 43（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e82aba8598536936931c6072ea692ab6db28b133 (https://github.com/sqlite/sqlite/commit/e82aba8598536936931c6072ea692ab6db28b133)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 3273；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e82aba8598536936931c6072ea692ab6db28b133 Refactor the expire-on-bind mechanism so that it is less likely to trigger :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3270,7 +3270,8 @@ int sqlite3ExprIsInteger(const Expr *p, int *pValue, Parse *pParse, int bRSI){
          && vv<=0x7fffffff
         ){
           *pValue = (int)vv;
-          rc = 1;       
+          rc = 1;
+          if( bRSI && vv<=1 ) bRSI = 2;
         }
         sqlite3ValueFree(pVal);
       }
@@ -7011,8 +7012,8 @@ static SQLITE_NOINLINE int exprCompareVariable(
 **
 ** If pParse is not NULL and SQLITE_EnableQPSG is off then TK_VARIABLE
 ** terms in pA with bindings in pParse->pReprepare can be matched against
-** literals in pB.  The pParse->pVdbe->expmask bitmask is updated for
-** each variable referenced.
+** literals in pB.  Each variable referenced is marked so that a new
+** binding causes a reprepare.  See sqlite3VdbeReprepareOnBind().
 */
 int sqlite3ExprCompare(
   const Parse *pParse,
@@ -7289,8 +7290,8 @@ static int sqlite3ExprIsIIF(sqlite3 *db, const Expr *pExpr){
 ** Expr.iTable<0 then assume a table number given by iTab.
 **
 ** If pParse is not NULL, then the values of bound variables in pE1 are
-** compared against literal values in pE2 and pParse->pVdbe->expmask is
-** modified to record which bound variables are referenced.  If pParse
+** compared against literal values in pE2, and each bound variable that
+** is referenced is marked for reprepare-on-bind.  If pParse
 ** is NULL, then false will be returned if pE1 contains any bound variables.
 **
 ** When in doubt, return false.  Returning true might give a performance
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3MemCompare`
- 外部函数：`sqlite3StrICmp`
- 外部函数：`sqlite3ValueFree`
- 外部函数：`sqlite3ValueFromExpr`
- 外部函数：`sqlite3VdbeGetBoundValue`
- 外部函数：`sqlite3VdbeReprepareOnBind`
- 外部函数：`sqlite3WindowCompare`
- 外部函数：`sqlite3_stricmp`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_value_type`
- 外部函数：`strcmp`
- 大写宏：`ALWAYS`
- 大写宏：`NULL`
- 大写宏：`SQLITE_AFF_BLOB`
- 大写宏：`SQLITE_NOINLINE`
- 大写宏：`SQLITE_OMIT_WINDOWFUNC`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SQLITE_UTF8`
- 大写宏：`TEXT`
- 大写宏：`TK_AGG_COLUMN`
- 大写宏：`TK_AGG_FUNCTION`
- 大写宏：`TK_COLLATE`
- 大写宏：`TK_COLUMN`
- 大写宏：`TK_FUNCTION`
- 大写宏：`TK_IN`
- 大写宏：`TK_NULL`
- 大写宏：`TK_RAISE`
- 大写宏：`TK_STRING`
- 大写宏：`TK_TRUEFALSE`
- 大写宏：`TK_TRUTH`
- 大写宏：`TK_VARIABLE`
- 大写宏：`UTF`
- 外部类型：`EP_Commuted`
- 外部类型：`EP_Distinct`
- 外部类型：`EP_FixedCol`
- 外部类型：`EP_IntValue`
- 外部类型：`EP_Reduced`
- 外部类型：`EP_TokenOnly`
- 外部类型：`EP_WinFunc`
- 外部类型：`EP_xIsSelect`
- 外部类型：`Expr`
- 外部类型：`ExprList`
- 外部类型：`For`
- 外部类型：`If`
- 外部类型：`Make`
- 外部类型：`Parse`
- 外部类型：`Returning`
- 外部类型：`SQLITE_EnableQPSG`
- 外部类型：`The`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-dffff90303` → 本草稿移入 `cases/defect/auto-sqlite-dffff90303/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
