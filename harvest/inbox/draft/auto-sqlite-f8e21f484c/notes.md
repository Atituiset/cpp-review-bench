# auto-sqlite-f8e21f484c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ad0675841e137c20bacbb3bc71b426f0cf9233e1](https://github.com/sqlite/sqlite/commit/ad0675841e137c20bacbb3bc71b426f0cf9233e1) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 81 |
| 编译错误数（gcc syntax-only） | 88（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ad0675841e137c20bacbb3bc71b426f0cf9233e1 (https://github.com/sqlite/sqlite/commit/ad0675841e137c20bacbb3bc71b426f0cf9233e1)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 4980；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ad0675841e137c20bacbb3bc71b426f0cf9233e1 When generating changesets and patchsets, have the session module consider primary key values to refer to the same row o :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2923,6 +2923,7 @@ static int sessionSelectStmt(
   SessionBuffer nooptest = {0, 0, 0};
   SessionBuffer pkfield = {0, 0, 0};
   SessionBuffer pkvar = {0, 0, 0};
+  SessionBuffer exact = {0, 0, 0};
 
   sessionAppendStr(&nooptest, ", 1", &rc);
 
@@ -2948,6 +2949,10 @@ static int sessionSelectStmt(
         zSep = ", ";
         sessionAppendIdent(&pkfield, azCol[i], &rc);
         sessionAppendPrintf(&pkvar, &rc, "?%d", i+1);
+        sessionAppendPrintf(&exact, &rc,
+            " AND typeof(\"%w\")=typeof(?%d) AND \"%w\"=?%d COLLATE BINARY",
+            azCol[i], i+1, azCol[i], i+1
+        );
       }else{
         sessionAppendPrintf(&nooptest, &rc, 
             " AND (?%d OR ?%d IS \"%w\".\"%w\")", i+1+nCol, i+1, zTab, azCol[i]
@@ -2956,11 +2961,20 @@ static int sessionSelectStmt(
     }
   }
 
+  /* If pzErrmsg is NULL, this statement is being prepared to generate
+  ** a changeset. In that case, only match rows for which the PRIMARY KEY
+  ** values are identical (same type and same bytes) to those bound, not
+  ** merely equal under the IS operator. Otherwise, changing a PRIMARY KEY
+  ** to an equal value (e.g. 'Ab' to 'ab' under NOCASE, or 2.0 to 2) would
+  ** cause the changes recorded for the old and new keys to both match
+  ** the new row. The IS terms are retained so that the PK index may still
+  ** be used.  */
   if( rc==SQLITE_OK ){
     zSql = sqlite3_mprintf(
-        "SELECT %s%s FROM %Q.%Q WHERE (%s) IS (%s)",
+        "SELECT %s%s FROM %Q.%Q WHERE (%s) IS (%s)%s",
         (char*)cols.aBuf, (bIgnoreNoop ? (char*)nooptest.aBuf : ""), 
-        zDb, zTab, (char*)pkfield.aBuf, (char*)pkvar.aBuf
+        zDb, zTab, (char*)pkfield.aBuf, (char*)pkvar.aBuf,
+        ((pzErrmsg==0 && exact.aBuf) ? (char*)exact.aBuf : "")
     );
     if( zSql==0 ) rc = SQLITE_NOMEM;
   }
@@ -3002,6 +3016,7 @@ static int sessionSelectStmt(
   sqlite3_free(nooptest.aBuf);
   sqlite3_free(pkfield.aBuf);
   sqlite3_free(pkvar.aBuf);
+  sqlite3_free(exact.aBuf);
   sqlite3_free(cols.aBuf);
   return rc;
 }
@@ -4959,6 +4974,18 @@ static int sessionConflictHandler(
   assert( SQLITE_CHANGESET_CONFLICT+1==SQLITE_CHANGESET_CONSTRAINT );
   assert( SQLITE_CHANGESET_DATA+1==SQLITE_CHANGESET_NOTFOUND );
 
+  if( p->bDeferConstraints && eType==SQLITE_CHANGESET_CONFLICT ){
+    /* Instead of invoking the conflict handler, append the change blob
+    ** to the SessionApplyCtx.constraints buffer. It is retried after
+    ** all other changes to the table have been applied, as a later
+    ** change may remove the cause of the conflict.  */
+    u8 *aBlob = &pIter->in.aData[pIter->in.iCurrent];
+    int nBlob = pIter->in.iNext - pIter->in.iCurrent;
+    rc = SQLITE_OK;
+    sessionAppendBlob(&p->constraints, aBlob, nBlob, &rc);
+    return rc;
+  }
+
   /* Bind the new.* PRIMARY KEY values to the SELECT statement. */
   if( pbReplace ){
     rc = sessionSeekToRow(pIter, p);
@@ -4977,15 +5004,8 @@ static int sessionConflictHandler(
     }
     rc = sqlite3_reset(p->pSelect);
   }else if( rc==SQLITE_OK ){
-    if( p->bDeferConstraints && eType==SQLITE_CHANGESET_CONFLICT ){
-      /* Instead of invoking the conflict handler, append the change blob
-      ** to the SessionApplyCtx.constraints buffer. */
-      u8 *aBlob = &pIter->in.aData[pIter->in.iCurrent];
-      int nBlob = pIter->in.iNext - pIter->in.iCurrent;
-      sessionAppendBlob(&p->constraints, aBlob, nBlob, &rc);
-      return rc;
-    }else if( p->bIgnoreNoop==0 || op!=SQLITE_DELETE 
-           || eType==SQLITE_CHANGESET_CONFLICT 
+    if( p->bIgnoreNoop==0 || op!=SQLITE_DELETE 
+     || eType==SQLITE_CHANGESET_CONFLICT 
     ){
       /* No other row with the new.* primary key. */
       res = xConflict(pCtx, eType+1, pIter);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`int`
- 外部函数：`memcpy`
- 外部函数：`operation`
- 外部函数：`sqlite3Strlen30`
- 外部函数：`sqlite3_bind_int`
- 外部函数：`sqlite3_bind_value`
- 外部函数：`sqlite3_clear_bindings`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_mprintf`
- 外部函数：`sqlite3_reset`
- 外部函数：`sqlite3_step`
- 外部函数：`sqlite3_value_blob`
- 外部函数：`sqlite3_value_text`
- 外部函数：`sqlite3_value_type`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`the`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`value`
- 外部函数：`xConflict`
- 外部函数：`xValue`
- 大写宏：`AND`
- 大写宏：`COVERAGE`
- 大写宏：`DELETE`
- 大写宏：`FROM`
- 大写宏：`KEY`
- 大写宏：`NOMEM`
- 大写宏：`NULL`
- 大写宏：`OOM`
- 大写宏：`OUT`
- 大写宏：`PRIMARY`
- 大写宏：`SELECT`
- 大写宏：`SQLITE_BLOB`
- 大写宏：`SQLITE_CHANGESET_CONFLICT`
- 大写宏：`SQLITE_CHANGESET_CONSTRAINT`
- 大写宏：`SQLITE_CHANGESET_DATA`
- 大写宏：`SQLITE_CHANGESET_NOTFOUND`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_DELETE`
- 大写宏：`SQLITE_INSERT`
- 大写宏：`SQLITE_MISUSE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_RANGE`
- 大写宏：`SQLITE_ROW`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SQLITE_UPDATE`
- 大写宏：`UPDATE`
- 大写宏：`WHERE`
- 外部类型：`Allocations`
- 外部类型：`Bind`
- 外部类型：`Buffer`
- 外部类型：`Changeset`
- 外部类型：`Changset`
- 外部类型：`Current`
- 外部类型：`Error`
- 外部类型：`If`
- 外部类型：`Index`
- 外部类型：`Input`
- 外部类型：`Instead`
- 外部类型：`It`
- 外部类型：`Iterator`
- 外部类型：`Make`
- 外部类型：`Neither`
- 外部类型：`New`
- 外部类型：`No`
- 外部类型：`Number`
- 外部类型：`Old`
- 外部类型：`Parameter`
- 外部类型：`Pointer`
- 外部类型：`Points`
- 外部类型：`Primary`
- 外部类型：`Return`
- 外部类型：`SQLite`
- 外部类型：`SessionApplyCtx`
- 外部类型：`SessionBuffer`
- 外部类型：`SessionInput`
- 外部类型：`Skip`
- 外部类型：`Statement`
- 外部类型：`String`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`True`
- 外部类型：`Unused`
- 外部类型：`Value`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-f8e21f484c` → 本草稿移入 `cases/defect/auto-sqlite-f8e21f484c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
