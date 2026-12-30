# auto-sqlite-cf14418e3c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#d02fea408b8cbd04f3f27b42ba1e3c89cfc21cf7](https://github.com/sqlite/sqlite/commit/d02fea408b8cbd04f3f27b42ba1e3c89cfc21cf7) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 15 |
| 编译错误数（gcc syntax-only） | 25（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d02fea408b8cbd04f3f27b42ba1e3c89cfc21cf7 (https://github.com/sqlite/sqlite/commit/d02fea408b8cbd04f3f27b42ba1e3c89cfc21cf7)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 1556；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d02fea408b8cbd04f3f27b42ba1e3c89cfc21cf7 Session extension: use the correct default value for a column added by ALTER TABLE if the DEFAULT is an identifier, or i :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1528,6 +1528,52 @@ static void sessionAppendPrintf(
   }
 }
 
+/*
+** Argument zDflt is the text of a column default value, as returned by
+** "PRAGMA table_xinfo". Append an SQL expression with the same value to
+** buffer p.
+**
+** This is usually just a copy of zDflt. The exception is an identifier, as
+** in "DEFAULT abc" or "DEFAULT [abc]". A DEFAULT clause interprets it as a
+** string, but an expression would interpret it as a column name.
+*/
+static void sessionAppendDflt(
+  SessionBuffer *p,               /* Buffer to append to */
+  const char *zDflt,              /* Text of default value */
+  int *pRc                        /* IN/OUT: Error code */
+){
+  /* Unquoted words that are not interpreted as strings */
+  static const char *azWord[] = {
+    "null", "true", "false", "current_date", "current_time",
+    "current_timestamp"
+  };
+  int bId;                        /* True if zDflt is an identifier */
+  int ii;
+
+  if( zDflt[0]=='"' || zDflt[0]=='[' || zDflt[0]=='`' ){
+    bId = 1;
+  }else{
+    for(ii=0; sqlite3IsIdChar((u8)zDflt[ii]); ii++){}
+    bId = (zDflt[ii]=='\0' && !sqlite3Isdigit(zDflt[0]));
+    for(ii=0; bId && ii<ArraySize(azWord); ii++){
+      if( sqlite3_stricmp(zDflt, azWord[ii])==0 ) bId = 0;
+    }
+  }
+
+  if( bId ){
+    char *zId = sqlite3_mprintf("%s", zDflt);
+    if( zId==0 ){
+      if( *pRc==SQLITE_OK ) *pRc = SQLITE_NOMEM;
+    }else{
+      sqlite3Dequote(zId);
+      sessionAppendPrintf(p, pRc, "%Q", zId);
+      sqlite3_free(zId);
+    }
+  }else{
+    sessionAppendStr(p, zDflt, pRc);
+  }
+}
+
 /*
 ** Prepare a statement against database handle db that SELECTs a single
 ** row containing the default values for each column in table pTab. For
@@ -1553,8 +1599,11 @@ static int sessionPrepareDfltStmt(
   sessionAppendPrintf(&sql, &rc, "SELECT");
   for(ii=0; ii<pTab->nCol; ii++){
     const char *zDflt = pTab->azDflt[ii] ? pTab->azDflt[ii] : "NULL";
-    sessionAppendPrintf(&sql, &rc, "%s%s", zSep, zDflt);
-    zSep = ", ";
+    sessionAppendStr(&sql, zSep, &rc);
+    sessionAppendDflt(&sql, zDflt, &rc);
+
+    /* The newline is required in case zDflt ends with a "--" comment. */
+    zSep = "\n, ";
   }
   if( rc==SQLITE_OK ){
     rc = sqlite3_prepare_v2(db, (const char*)sql.aBuf, -1, ppStmt, 0);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memcpy`
- 外部函数：`sqlite3Strlen30`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_prepare_v2`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 大写宏：`NULL`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 外部类型：`Allocations`
- 外部类型：`Buffer`
- 外部类型：`For`
- 外部类型：`It`
- 外部类型：`Prepare`
- 外部类型：`SELECTs`
- 外部类型：`SessionBuffer`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-cf14418e3c` → 本草稿移入 `cases/defect/auto-sqlite-cf14418e3c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
