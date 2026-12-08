# auto-sqlite-d9924a80ed

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#38e34e98a838adbdbff5f4a6bf1f0ac20d443670](https://github.com/sqlite/sqlite/commit/38e34e98a838adbdbff5f4a6bf1f0ac20d443670) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 66 |
| 编译错误数（gcc syntax-only） | 51（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #38e34e98a838adbdbff5f4a6bf1f0ac20d443670 (https://github.com/sqlite/sqlite/commit/38e34e98a838adbdbff5f4a6bf1f0ac20d443670)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 38e34e98a838adbdbff5f4a6bf1f0ac20d443670 Recognize a single space character as a special case in the SQL parser and :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -642,6 +642,11 @@ int sqlite3RunParser(Parse *pParse, const char *zSql){
   pParentParse = db->pParse;
   db->pParse = pParse;
   while( 1 ){
+    if( zSql[0]==' ' && AtomicLoad(&db->u1.isInterrupted)==0 ){
+      /* A single space is common. Skip it here to avoid unnecessary work. */
+      zSql++;
+      mxSqlLen--;
+    }
     n = sqlite3GetToken((u8*)zSql, &tokenType);
     mxSqlLen -= n;
     if( mxSqlLen<0 ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3Isdigit`
- 外部函数：`sqlite3Isspace`
- 外部函数：`sqlite3Isxdigit`
- 外部函数：`testcase`
- 大写宏：`BLOB`
- 大写宏：`BOM`
- 大写宏：`CC_`
- 大写宏：`SQL`
- 大写宏：`SQLITE_DIGIT_SEPARATOR`
- 大写宏：`SQLITE_OMIT_FLOATING_POINT`
- 大写宏：`SQLITE_OMIT_HEX_INTEGER`
- 大写宏：`TK_BITAND`
- 大写宏：`TK_BITNOT`
- 大写宏：`TK_BITOR`
- 大写宏：`TK_COMMA`
- 大写宏：`TK_COMMENT`
- 大写宏：`TK_CONCAT`
- 大写宏：`TK_DOT`
- 大写宏：`TK_EQ`
- 大写宏：`TK_GE`
- 大写宏：`TK_GT`
- 大写宏：`TK_ID`
- 大写宏：`TK_ILLEGAL`
- 大写宏：`TK_INTEGER`
- 大写宏：`TK_LE`
- 大写宏：`TK_LP`
- 大写宏：`TK_LSHIFT`
- 大写宏：`TK_LT`
- 大写宏：`TK_MINUS`
- 大写宏：`TK_NE`
- 大写宏：`TK_PLUS`
- 大写宏：`TK_PTR`
- 大写宏：`TK_QNUMBER`
- 大写宏：`TK_REM`
- 大写宏：`TK_RP`
- 大写宏：`TK_RSHIFT`
- 大写宏：`TK_SEMI`
- 大写宏：`TK_SLASH`
- 大写宏：`TK_SPACE`
- 大写宏：`TK_STAR`
- 大写宏：`TK_STRING`
- 大写宏：`UTF8`
- 外部类型：`Alphabetic`
- 外部类型：`Alphabetics`
- 外部类型：`Bitwise`
- 外部类型：`Digits`
- 外部类型：`Fall`
- 外部类型：`First`
- 外部类型：`IDs`
- 外部类型：`If`
- 外部类型：`Minus`
- 外部类型：`Numeric`
- 外部类型：`Part`
- 外部类型：`See`
- 外部类型：`Space`
- 外部类型：`String`
- 外部类型：`Switch`
- 外部类型：`The`
- 外部类型：`Usable`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d9924a80ed` → 本草稿移入 `cases/defect/auto-sqlite-d9924a80ed/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
