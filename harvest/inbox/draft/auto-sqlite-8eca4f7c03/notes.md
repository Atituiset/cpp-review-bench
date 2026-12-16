# auto-sqlite-8eca4f7c03

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b0bd9841a570a7548fe027cecb06ade67664dafd](https://github.com/sqlite/sqlite/commit/b0bd9841a570a7548fe027cecb06ade67664dafd) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 95 |
| 编译错误数（gcc syntax-only） | 22（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b0bd9841a570a7548fe027cecb06ade67664dafd (https://github.com/sqlite/sqlite/commit/b0bd9841a570a7548fe027cecb06ade67664dafd)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 1106；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b0bd9841a570a7548fe027cecb06ade67664dafd Fix the tail pointer from sqlite3_prepare16() and its variants when the input :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1095,16 +1095,17 @@ static int sqlite3Prepare16(
   zSql8 = sqlite3Utf16to8(db, zSql, nBytes, SQLITE_UTF16NATIVE);
   if( zSql8 ){
     rc = sqlite3LockAndPrepare(db, zSql8, -1, prepFlags, 0, ppStmt, &zTail8);
+  }else if( !db->mallocFailed ){
+    sqlite3ErrorWithMsg(db, SQLITE_TOOBIG, "statement too long");
+    rc = SQLITE_TOOBIG;
   }
 
   if( zTail8 && pzTail ){
-    /* If sqlite3_prepare returns a tail pointer, we calculate the
-    ** equivalent pointer into the UTF-16 string by counting the unicode
-    ** characters between zSql8 and zTail8, and then returning a pointer
-    ** the same number of characters into the UTF-16 string.
+    /* If sqlite3_prepare returns a tail pointer, find the point in the
+    ** UTF-16 input that translates into the same place in zSql8.
     */
-    int chars_parsed = sqlite3Utf8CharLen(zSql8, (int)(zTail8-zSql8));
-    *pzTail = (u8 *)zSql + sqlite3Utf16ByteLen(zSql, nBytes, chars_parsed);
+    *pzTail = (u8 *)zSql + sqlite3Utf16ByteLen(zSql, nBytes,
+                                               (int)(zTail8-zSql8));
   }
   sqlite3DbFree(db, zSql8); 
   rc = sqlite3ApiExit(db, rc);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memset`
- 外部函数：`sqlite3ApiExit`
- 外部函数：`sqlite3BtreeBeginTrans`
- 外部函数：`sqlite3BtreeCommit`
- 外部函数：`sqlite3BtreeGetMeta`
- 外部函数：`sqlite3BtreeHoldsMutex`
- 外部函数：`sqlite3BtreeLeaveAll`
- 外部函数：`sqlite3BtreeSchemaLocked`
- 外部函数：`sqlite3BtreeTxnState`
- 外部函数：`sqlite3DbFree`
- 外部函数：`sqlite3DbNNFreeNN`
- 外部函数：`sqlite3DbStrNDup`
- 外部函数：`sqlite3Error`
- 外部函数：`sqlite3ErrorClear`
- 外部函数：`sqlite3ErrorMsg`
- 外部函数：`sqlite3ErrorWithMsg`
- 外部函数：`sqlite3ExprListDelete`
- 外部函数：`sqlite3OomFault`
- 外部函数：`sqlite3ParseObjectInit`
- 外部函数：`sqlite3ResetOneSchema`
- 外部函数：`sqlite3RunParser`
- 外部函数：`sqlite3SafetyCheckOk`
- 外部函数：`sqlite3SchemaMutexHeld`
- 外部函数：`sqlite3Utf16ByteLen`
- 外部函数：`sqlite3Utf16to8`
- 外部函数：`sqlite3Utf8CharLen`
- 外部函数：`sqlite3VdbeFinalize`
- 外部函数：`sqlite3VdbeSetSql`
- 外部函数：`sqlite3VtabUnlockList`
- 外部函数：`sqlite3_mutex_enter`
- 外部函数：`sqlite3_mutex_held`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqlite3_stmt_isexplain`
- 外部函数：`testcase`
- 外部函数：`xCleanup`
- 大写宏：`ALWAYS`
- 大写宏：`BTREE_SCHEMA_VERSION`
- 大写宏：`OUT`
- 大写宏：`PARSE_HDR`
- 大写宏：`PARSE_HDR_SZ`
- 大写宏：`PARSE_TAIL`
- 大写宏：`PARSE_TAIL_SZ`
- 大写宏：`READ_UNCOMMITTED`
- 大写宏：`SQL`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ENABLE_API_ARMOR`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_ERROR_RETRY`
- 大写宏：`SQLITE_IOERR_NOMEM`
- 大写宏：`SQLITE_LIMIT_RECURSION`
- 大写宏：`SQLITE_LIMIT_SQL_LENGTH`
- 大写宏：`SQLITE_MAX_RECURSION`
- 大写宏：`SQLITE_MISUSE_BKPT`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NOMEM_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_OMIT_SHARED_CACHE`
- 大写宏：`SQLITE_OMIT_VIRTUALTABLE`
- 大写宏：`SQLITE_PREPARE_`
- 大写宏：`SQLITE_PREPARE_PERSISTENT`
- 大写宏：`SQLITE_SCHEMA`
- 大写宏：`SQLITE_TOOBIG`
- 大写宏：`SQLITE_TXN_NONE`
- 大写宏：`SQLITE_UTF16NATIVE`
- 大写宏：`UTF`
- 外部类型：`Btree`
- 外部类型：`Check`
- 外部类型：`Close`
- 外部类型：`DB_SchemaLoaded`
- 外部类型：`Database`
- 外部类型：`Delete`
- 外部类型：`DisableLookaside`
- 外部类型：`Disaster`
- 外部类型：`End`
- 外部类型：`For`
- 外部类型：`Hence`
- 外部类型：`If`
- 外部类型：`Length`
- 外部类型：`Loop`
- 外部类型：`Make`
- 外部类型：`Note`
- 外部类型：`Parse`
- 外部类型：`ParseCleanup`
- 外部类型：`Parsing`
- 外部类型：`Read`
- 外部类型：`Refuse`
- 外部类型：`Result`
- 外部类型：`Retry`
- 外部类型：`SQLITE_ReadUncommit`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`TriggerPrg`
- 外部类型：`True`
- 外部类型：`Vdbe`
- 外部类型：`Were`
- 外部类型：`Zero`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-8eca4f7c03` → 本草稿移入 `cases/defect/auto-sqlite-8eca4f7c03/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
