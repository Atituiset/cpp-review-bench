# auto-sqlite-5d98dc6204

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#46d602a3945b411a03743fe162d7403d97e1aa42](https://github.com/sqlite/sqlite/commit/46d602a3945b411a03743fe162d7403d97e1aa42) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 18 |
| 编译错误数（gcc syntax-only） | 22（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #46d602a3945b411a03743fe162d7403d97e1aa42 (https://github.com/sqlite/sqlite/commit/46d602a3945b411a03743fe162d7403d97e1aa42)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 424；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 46d602a3945b411a03743fe162d7403d97e1aa42 Merge trunk into the post-release-tweaks branch. :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -221,6 +221,32 @@ static const sqlite3_io_methods apnd_io_methods = {
   apndUnfetch                     /* xUnfetch */
 };
 
+/* Methods for a file whose underlying VFS has no shared-memory methods.
+** Leaving xShmMap NULL tells SQLite not to use WAL mode on this file,
+** just as it would for the underlying VFS.
+*/
+static const sqlite3_io_methods apnd_noshm_io_methods = {
+  3,                              /* iVersion */
+  apndClose,                      /* xClose */
+  apndRead,                       /* xRead */
+  apndWrite,                      /* xWrite */
+  apndTruncate,                   /* xTruncate */
+  apndSync,                       /* xSync */
+  apndFileSize,                   /* xFileSize */
+  apndLock,                       /* xLock */
+  apndUnlock,                     /* xUnlock */
+  apndCheckReservedLock,          /* xCheckReservedLock */
+  apndFileControl,                /* xFileControl */
+  apndSectorSize,                 /* xSectorSize */
+  apndDeviceCharacteristics,      /* xDeviceCharacteristics */
+  0,                              /* xShmMap */
+  0,                              /* xShmLock */
+  0,                              /* xShmBarrier */
+  0,                              /* xShmUnmap */
+  apndFetch,                      /* xFetch */
+  apndUnfetch                     /* xUnfetch */
+};
+
 /*
 ** Close an apnd-file.
 */
@@ -421,14 +447,21 @@ static int apndFetch(
     return SQLITE_IOERR; /* Cannot read what is not yet there. */
   }
   pFile = ORIGFILE(pFile);
-  return pFile->pMethods->xFetch(pFile, iOfst+p->iPgOne, iAmt, pp);
+  if( pFile->pMethods->iVersion>2 && pFile->pMethods->xFetch ){
+    return pFile->pMethods->xFetch(pFile, iOfst+p->iPgOne, iAmt, pp);
+  }
+  *pp = 0;
+  return SQLITE_OK;
 }
 
 /* Release a memory-mapped page */
 static int apndUnfetch(sqlite3_file *pFile, sqlite3_int64 iOfst, void *pPage){
   ApndFile *p = (ApndFile *)pFile;
   pFile = ORIGFILE(pFile);
-  return pFile->pMethods->xUnfetch(pFile, iOfst+p->iPgOne, pPage);
+  if( pFile->pMethods->iVersion>2 && pFile->pMethods->xUnfetch ){
+    return pFile->pMethods->xUnfetch(pFile, iOfst+p->iPgOne, pPage);
+  }
+  return SQLITE_OK;
 }
 
 /*
@@ -540,6 +573,9 @@ static int apndOpen(
     pFile->pMethods = 0;
     return rc;
   }
+  if( pBaseFile->pMethods->iVersion<2 || pBaseFile->pMethods->xShmMap==0 ){
+    pFile->pMethods = &apnd_noshm_io_methods;
+  }
   if( apndIsOrdinaryDatabaseFile(sz, pBaseFile) ){
     /* The file being opened appears to be just an ordinary DB. Copy
     ** the base dispatch-table so this instance mimics the base VFS. 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`memcmp`
- 外部函数：`xFetch`
- 外部函数：`xRead`
- 外部函数：`xUnfetch`
- 大写宏：`SQLITE_IOERR`
- 大写宏：`SQLITE_OK`
- 大写宏：`VFS`
- 外部类型：`ApndFile`
- 外部类型：`Cannot`
- 外部类型：`Close`
- 外部类型：`Copy`
- 外部类型：`If`
- 外部类型：`It`
- 外部类型：`Of`
- 外部类型：`Release`
- 外部类型：`SQLite`
- 外部类型：`SQLite3`
- 外部类型：`Start`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5d98dc6204` → 本草稿移入 `cases/defect/auto-sqlite-5d98dc6204/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
