# auto-sqlite-a2659cf37b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#feab0b77a4d3f9167f1307cdf3d0cc3487fdb3f8](https://github.com/sqlite/sqlite/commit/feab0b77a4d3f9167f1307cdf3d0cc3487fdb3f8) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-05 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 44 |
| 编译错误数（gcc syntax-only） | 9（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #feab0b77a4d3f9167f1307cdf3d0cc3487fdb3f8 (https://github.com/sqlite/sqlite/commit/feab0b77a4d3f9167f1307cdf3d0cc3487fdb3f8)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT feab0b77a4d3f9167f1307cdf3d0cc3487fdb3f8 Fix a QRF extension CSV export regression, introduced in [dbc1d6f0a3], which left blobs unquoted. [bugs:ad27b7b00b|Bug r :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1040,6 +1040,49 @@ static void qrfEncodeText(Qrf *p, sqlite3_str *pOut, const char *zTxt){
   }
 }
 
+/*
+** Append the n-byte BLOB a[] to pOut as a CSV field.  The rules for
+** quoting are the same as for text in qrfEncodeText(), except that
+** zero bytes are kept rather than ending the value.
+*/
+static void qrfEncodeCsvBlob(
+  Qrf *p,                    /* The formatter */
+  sqlite3_str *pOut,         /* Append the field here */
+  const unsigned char *a,    /* The BLOB content */
+  int n                      /* Number of bytes in a[] */
+){
+  int iStart = sqlite3_str_length(pOut);
+  const char *zSep = p->spec.zColumnSep;
+  int nSep = (int)strlen(zSep);
+  int bQuote = 0;
+  int i, j;
+  for(i=0; i<n && !bQuote; i++){
+    if( qrfCsvQuote[a[i]]
+     || (i+nSep<=n && memcmp(&a[i], zSep, nSep)==0)
+    ){
+      bQuote = 1;
+    }
+  }
+  if( !bQuote ){
+    sqlite3_str_append(pOut, (const char*)a, n);
+  }else{
+    sqlite3_str_append(pOut, "\"", 1);
+    for(i=j=0; i<n; i++){
+      if( a[i]=='"' ){
+        /* Write through the quote, then start the next run on that
+        ** same quote so that it comes out twice. */
+        sqlite3_str_append(pOut, (const char*)&a[j], i+1-j);
+        j = i;
+      }
+    }
+    sqlite3_str_append(pOut, (const char*)&a[j], n-j);
+    sqlite3_str_append(pOut, "\"", 1);
+  }
+  if( p->spec.eEsc!=QRF_ESC_Off ){
+    qrfEscape(p->spec.eEsc, pOut, iStart);
+  }
+}
+
 /*
 ** Do a quick sanity check to see aBlob[0..nBlob-1] is valid JSONB
 ** return true if it is and false if it is not.
@@ -1277,6 +1320,11 @@ static void qrfRenderValue(Qrf *p, sqlite3_str *pOut, int iCol){
           if( p->spec.eBlob==QRF_BLOB_Auto && p->spec.eStyle==QRF_STYLE_Html ){
             const char *zTxt = (const char*)sqlite3_column_text(p->pStmt,iCol);
             qrfEncodeText(p, pOut, zTxt);
+          }else if( p->spec.eText==QRF_TEXT_Csv ){
+            /* Unquoted CSV output of a BLOB cannot always be read back */
+            const unsigned char *a = sqlite3_column_blob(p->pStmt,iCol);
+            int nBlob = sqlite3_column_bytes(p->pStmt,iCol);
+            qrfEncodeCsvBlob(p, pOut, a, nBlob);
           }else{
             const void *pBlob = sqlite3_column_blob(p->pStmt,iCol);
             int nBlob = sqlite3_column_bytes(p->pStmt,iCol);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__attribute__`
- 外部函数：`memmove`
- 外部函数：`qrfDigit`
- 外部函数：`qrfSpace`
- 外部函数：`sqlite3_str_append`
- 外部函数：`sqlite3_str_appendall`
- 外部函数：`sqlite3_str_appendchar`
- 外部函数：`sqlite3_str_appendf`
- 外部函数：`sqlite3_str_errcode`
- 外部函数：`sqlite3_str_length`
- 外部函数：`sqlite3_str_value`
- 外部函数：`strcmp`
- 外部函数：`strlen`
- 外部函数：`strspn`
- 外部函数：`strstr`
- 大写宏：`FALLTHRU`
- 外部类型：`Begin`
- 外部类型：`Bytes`
- 外部类型：`Convert`
- 外部类型：`Copy`
- 外部类型：`Count`
- 外部类型：`Early`
- 外部类型：`Find`
- 外部类型：`Hexadecimal`
- 外部类型：`Inf`
- 外部类型：`Loop`
- 外部类型：`Make`
- 外部类型：`Number`
- 外部类型：`QRF_ESC_Ascii`
- 外部类型：`QRF_ESC_Off`
- 外部类型：`QRF_ESC_Symbol`
- 外部类型：`QRF_TEXT_Csv`
- 外部类型：`QRF_TEXT_Html`
- 外部类型：`QRF_TEXT_Json`
- 外部类型：`QRF_TEXT_Relaxed`
- 外部类型：`QRF_TEXT_Sql`
- 外部类型：`QRF_TEXT_Tcl`
- 外部类型：`Qrf`
- 外部类型：`Real`
- 外部类型：`String`
- 外部类型：`Text`
- 外部类型：`Where`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-a2659cf37b` → 本草稿移入 `cases/defect/auto-sqlite-a2659cf37b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
