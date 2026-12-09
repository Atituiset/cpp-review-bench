# auto-sqlite-043424f0d6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#cb28ed859db05209b0edaaa90fae808b525c1feb](https://github.com/sqlite/sqlite/commit/cb28ed859db05209b0edaaa90fae808b525c1feb) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 45 |
| 编译错误数（gcc syntax-only） | 1（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #cb28ed859db05209b0edaaa90fae808b525c1feb (https://github.com/sqlite/sqlite/commit/cb28ed859db05209b0edaaa90fae808b525c1feb)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2359；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT cb28ed859db05209b0edaaa90fae808b525c1feb Fix thread-race added by [22f47cf430] (2018-07-26, first released :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2356,14 +2356,22 @@ static int unixClose(sqlite3_file *id){
   */
   assert( pFile->pInode->nLock>0 || pFile->pInode->bProcessLock==0 );
   sqlite3_mutex_enter(pInode->pLockMutex);
-  if( pInode->nLock && pFile->h>=0 ){
-    /* If there are outstanding locks, do not actually close the file just
-    ** yet because that would clear those locks.  Instead, add the file
-    ** descriptor to pInode->pUnused list.  It will be automatically closed
-    ** when the last lock is cleared.  Skip this if the file descriptor
-    ** was already closed by SQLITE_FCNTL_NULL_IO.
-    */
-    setPendingFd(pFile);
+  if( pFile->h>=0 ){       /* h<0 if already closed by SQLITE_FCNTL_NULL_IO */
+    if( pInode->nLock ){
+      /* If there are outstanding locks, do not actually close the file just
+      ** yet because that would clear those locks.  Instead, add the file
+      ** descriptor to pInode->pUnused list.  It will be automatically closed
+      ** when the last lock is cleared.
+      */
+      setPendingFd(pFile);
+    }else{
+      /* Close the file while still holding pLockMutex.  Otherwise another
+      ** connection in this process might take a lock on the same file
+      ** before the close(), and the close() would silently release it.
+      */
+      robust_close(pFile, pFile->h, __LINE__);
+      pFile->h = -1;
+    }
   }
   sqlite3_mutex_leave(pInode->pLockMutex);
   releaseInodeInfo(pFile);
@@ -3395,13 +3403,22 @@ static int afpClose(sqlite3_file *id) {
   if( pFile->pInode ){
     unixInodeInfo *pInode = pFile->pInode;
     sqlite3_mutex_enter(pInode->pLockMutex);
-    if( pInode->nLock ){
-      /* If there are outstanding locks, do not actually close the file just
-      ** yet because that would clear those locks.  Instead, add the file
-      ** descriptor to pInode->aPending.  It will be automatically closed when
-      ** the last lock is cleared.
-      */
-      setPendingFd(pFile);
+    if( pFile->h>=0 ){     /* h<0 if already closed by SQLITE_FCNTL_NULL_IO */
+      if( pInode->nLock ){
+        /* If there are outstanding locks, do not actually close the file
+        ** just yet because that would clear those locks.  Instead, add the
+        ** file descriptor to pInode->pUnused.  It will be automatically
+        ** closed when the last lock is cleared.
+        */
+        setPendingFd(pFile);
+      }else{
+        /* Close the file while still holding pLockMutex.  Otherwise another
+        ** connection in this process might take a lock on the same file
+        ** before the close(), and the close() would silently release it.
+        */
+        robust_close(pFile, pFile->h, __LINE__);
+        pFile->h = -1;
+      }
     }
     sqlite3_mutex_leave(pInode->pLockMutex);
   }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`build`
- 外部函数：`defined`
- 外部函数：`int`
- 外部函数：`memset`
- 外部函数：`s`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_log`
- 外部函数：`sqlite3_mutex_enter`
- 外部函数：`sqlite3_mutex_free`
- 外部函数：`sqlite3_mutex_held`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqlite3_mutex_notheld`
- 外部函数：`strerror`
- 外部函数：`strerror_r`
- 大写宏：`ALWAYS`
- 大写宏：`ANDROID`
- 大写宏：`GNU`
- 大写宏：`HAVE_STRERROR_R`
- 大写宏：`POSIX`
- 大写宏：`SDK`
- 大写宏：`SQLITE_FCNTL_NULL_IO`
- 大写宏：`SQLITE_IOERR_CLOSE`
- 大写宏：`SQLITE_THREADSAFE`
- 大写宏：`STRERROR_R_CHAR_P`
- 大写宏：`USE_PREAD64`
- 外部类型：`An`
- 外部类型：`Android`
- 外部类型：`File`
- 外部类型：`Forum`
- 外部类型：`If`
- 外部类型：`Incorrectly`
- 外部类型：`Instead`
- 外部类型：`It`
- 外部类型：`Message`
- 外部类型：`Name`
- 外部类型：`Non`
- 外部类型：`Not`
- 外部类型：`Otherwise`
- 外部类型：`SQLite`
- 外部类型：`Saved`
- 外部类型：`Skip`
- 外部类型：`Source`
- 外部类型：`That`
- 外部类型：`This`
- 外部类型：`UnixUnusedFd`
- 外部类型：`unixFile`
- 外部类型：`unixInodeInfo`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-043424f0d6` → 本草稿移入 `cases/defect/auto-sqlite-043424f0d6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
