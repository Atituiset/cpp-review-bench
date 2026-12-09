# auto-sqlite-13777b3c0a

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e524460b1b24fd5eff4a5952f8ece42115006d4f](https://github.com/sqlite/sqlite/commit/e524460b1b24fd5eff4a5952f8ece42115006d4f) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 50 |
| 编译错误数（gcc syntax-only） | 59（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e524460b1b24fd5eff4a5952f8ece42115006d4f (https://github.com/sqlite/sqlite/commit/e524460b1b24fd5eff4a5952f8ece42115006d4f)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 2699；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e524460b1b24fd5eff4a5952f8ece42115006d4f Create a fast-path for the common cases when rendering JSONB as text. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2516,6 +2516,51 @@ static SQLITE_NOINLINE u32 jsonTranslateBlobInt5ToText(
   return i+n+sz;
 }
 
+/*
+** Render the JSONB element at pParse->aBlob[i] as text, followed by the
+** single character cSep, and return the index of the next element.
+** Small strings and numbers are rendered here directly, as they are the
+** most common elements.  Everything else goes to jsonTranslateBlobToText().
+*/
+static SQLITE_INLINE u32 jsonTranslateElementToText(
+  JsonParse *pParse,             /* the complete parse of the JSON */
+  u32 i,                         /* Start rendering at this index */
+  JsonString *pOut,              /* Write JSON here */
+  char cSep                      /* Append this character afterwards */
+){
+  u8 c;
+  u32 sz;
+  assert( pParse->delta==0 );
+  if( ALWAYS(i<pParse->nBlob)    /* Already checked by caller */
+   && (sz = (c = pParse->aBlob[i])>>4)<=11
+   && i+1+sz<=pParse->nBlob
+   && pOut->nUsed+sz+3<=pOut->nAlloc
+  ){
+    char *z = pOut->zBuf + pOut->nUsed;
+    switch( c & 0x0f ){
+      case JSONB_TEXT:
+      case JSONB_TEXTJ: {
+        z[0] = '"';
+        memcpy(z+1, &pParse->aBlob[i+1], sz);
+        z[sz+1] = '"';
+        z[sz+2] = cSep;
+        pOut->nUsed += sz+3;
+        return i+1+sz;
+      }
+      case JSONB_INT:
+      case JSONB_FLOAT: {
+        if( sz==0 ) break;
+        memcpy(z, &pParse->aBlob[i+1], sz);
+        z[sz] = cSep;
+        pOut->nUsed += sz+1;
+        return i+1+sz;
+      }
+    }
+  }
+  i = jsonTranslateBlobToText(pParse, i, pOut);
+  jsonAppendChar(pOut, cSep);
+  return i;
+}
 
 /*
 ** Translate the binary JSONB representation of JSON beginning at
@@ -2696,8 +2741,7 @@ static u32 jsonTranslateBlobToText(
         jsonStringTooDeep(pOut);
       }
       while( j<iEnd && pOut->eErr==0 ){
-        j = jsonTranslateBlobToText(pParse, j, pOut);
-        jsonAppendChar(pOut, ',');
+        j = jsonTranslateElementToText(pParse, j, pOut, ',');
       }
       pParse->iDepth--;
       if( j>iEnd ) pOut->eErr |= JSTRING_MALFORMED;
@@ -2714,11 +2758,16 @@ static u32 jsonTranslateBlobToText(
         jsonStringTooDeep(pOut);
       }
       while( j<iEnd && pOut->eErr==0 ){
-        j = jsonTranslateBlobToText(pParse, j, pOut);
-        jsonAppendChar(pOut, (x++ & 1) ? ',' : ':');
+        /* Render one label and its value */
+        j = jsonTranslateElementToText(pParse, j, pOut, ':');
+        if( j>=iEnd || pOut->eErr ){
+          x = 1;  /* The label has no value */
+          break;
+        }
+        j = jsonTranslateElementToText(pParse, j, pOut, ',');
       }
       pParse->iDepth--;
-      if( (x & 1)!=0 || j>iEnd ) pOut->eErr |= JSTRING_MALFORMED;
+      if( x || j>iEnd ) pOut->eErr |= JSTRING_MALFORMED;
       if( sz>0 ) jsonStringTrimOneChar(pOut);
       jsonAppendChar(pOut, '}');
       break;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`jsonConvertInteger`
- 外部函数：`memcpy`
- 外部函数：`sqlite3HexToInt`
- 外部函数：`sqlite3Isdigit`
- 外部函数：`sqlite3Isxdigit`
- 外部函数：`sqlite3RCStrNew`
- 外部函数：`sqlite3RCStrResize`
- 外部函数：`sqlite3RCStrUnref`
- 外部函数：`sqlite3_context_db_handle`
- 外部函数：`sqlite3_result_error`
- 外部函数：`sqlite3_result_error_nomem`
- 外部函数：`sqlite3_result_error_toobig`
- 外部函数：`sqlite3_user_data`
- 外部函数：`sqlite3_vsnprintf`
- 外部函数：`strlen`
- 外部函数：`testcase`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`BLOB`
- 大写宏：`JSON`
- 大写宏：`JSON5`
- 大写宏：`JSONB`
- 大写宏：`NO_TEST`
- 大写宏：`SQL`
- 大写宏：`SQLITE_LIMIT_LENGTH`
- 大写宏：`SQLITE_NOINLINE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PTR_TO_INT`
- 大写宏：`SQLITE_TOOBIG`
- 大写宏：`UTF8`
- 外部类型：`An`
- 外部类型：`Do`
- 外部类型：`Error`
- 外部类型：`Exit`
- 外部类型：`Float`
- 外部类型：`Header`
- 外部类型：`Index`
- 外部类型：`Integer`
- 外部类型：`JsonParse`
- 外部类型：`JsonString`
- 外部类型：`Keep`
- 外部类型：`Malformed`
- 外部类型：`Note`
- 外部类型：`Os`
- 外部类型：`Out`
- 外部类型：`Payload`
- 外部类型：`Quirks`
- 外部类型：`Start`
- 外部类型：`Text`
- 外部类型：`The`
- 外部类型：`Translate`
- 外部类型：`Use`
- 外部类型：`Write`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-13777b3c0a` → 本草稿移入 `cases/defect/auto-sqlite-13777b3c0a/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
