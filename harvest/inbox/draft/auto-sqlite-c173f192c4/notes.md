# auto-sqlite-c173f192c4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#bffa8e02d334d16a552ec0abcc09eaf65a3e72a0](https://github.com/sqlite/sqlite/commit/bffa8e02d334d16a552ec0abcc09eaf65a3e72a0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-11-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 2（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #bffa8e02d334d16a552ec0abcc09eaf65a3e72a0 (https://github.com/sqlite/sqlite/commit/bffa8e02d334d16a552ec0abcc09eaf65a3e72a0)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 1604；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT bffa8e02d334d16a552ec0abcc09eaf65a3e72a0 If GENERATE ALWAYS has a comment in the middle, do not confuse it for a :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1597,18 +1597,23 @@ void sqlite3AddColumn(Parse *pParse, Token sName, Token sType){
   /* Because keywords GENERATE ALWAYS can be converted into identifiers
   ** by the parser, we can sometimes end up with a typename that ends
   ** with "generated always".  Check for this case and omit the surplus
-  ** text. */
+  ** text.  Tokenize the typename so that comments between the keywords
+  ** are handled correctly. */
+#ifndef SQLITE_OMIT_GENERATED_COLUMNS
   if( sType.n>=16 && sqlite3_strnicmp(sType.z+(sType.n-6),"always",6)==0 ){
-    u32 nType = sType.n - 6;
-    while( ALWAYS(nType>0) && sqlite3Isspace(sType.z[nType-1]) ) nType--;
-    if( nType>=9 && nType<(sType.n - 6)
-     && sqlite3_strnicmp(sType.z+(nType-9),"generated",9)==0
-     && (nType==9 || sqlite3Isspace(sType.z[nType-10]))
-    ){
-      sType.n = nType - 9;
-      while( sType.n>0 && sqlite3Isspace(sType.z[sType.n-1]) ) sType.n--;
-    }
+    int tk1 = 0, tk2 = 0;     /* Types of the last two tokens */
+    int e1 = 0, e2 = 0, e3 = 0;  /* Ends of the last three tokens */
+    u32 iTok = 0;
+    while( iTok<sType.n ){
+      int tk;
+      iTok += sqlite3GetToken((const u8*)&sType.z[iTok], &tk);
+      if( tk==TK_SPACE || tk==TK_COMMENT ) continue;
+      tk2 = tk1;  tk1 = tk;
+      e3 = e2;  e2 = e1;  e1 = iTok;
+    }
+    if( tk1==TK_ALWAYS && tk2==TK_GENERATED ) sType.n = e3;
   }
+#endif
 
   /* Check for standard typenames.  For standard typenames we will
   ** set the Column.eType field rather than storing the typename after
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3Isspace`
- 外部函数：`sqlite3_strnicmp`
- 大写宏：`ALWAYS`
- 大写宏：`GENERATE`
- 外部类型：`Because`
- 外部类型：`Check`
- 外部类型：`Column`
- 外部类型：`For`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-sqlite-c173f192c4` → 本草稿移入 `cases/defect/auto-sqlite-c173f192c4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
