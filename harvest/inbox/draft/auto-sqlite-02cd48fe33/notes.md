# auto-sqlite-02cd48fe33

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#02256fd631f3d8f823ba171a495ff4cf472153b5](https://github.com/sqlite/sqlite/commit/02256fd631f3d8f823ba171a495ff4cf472153b5) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-20 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 193 |
| 编译错误数（gcc syntax-only） | 101（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #02256fd631f3d8f823ba171a495ff4cf472153b5 (https://github.com/sqlite/sqlite/commit/02256fd631f3d8f823ba171a495ff4cf472153b5)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 8（原始 PR diff 行 1640；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 02256fd631f3d8f823ba171a495ff4cf472153b5 Ensure that the pager page-size is always be restored following a hot-journal rollback, even if errors occur. Bug 36 of  :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1628,6 +1628,10 @@ static int writeJournalHdr(Pager *pPager){
 ** is set to the value read from the journal header. SQLITE_OK is returned
 ** in this case.
 **
+** If the header is the first in the journal file, *pPageSize is set to the
+** page-size used by the journal. Otherwise, *pPageSize is not modified. This
+** function does not change the page-size of the pager itself.
+**
 ** If the journal header file appears to be corrupted, SQLITE_DONE is
 ** returned and *pNRec and *PDbSize are undefined.  If JOURNAL_HDR_SZ bytes
 ** cannot be read from the journal file an error code is returned.
@@ -1637,7 +1641,8 @@ static int readJournalHdr(
   int isHot,
   i64 journalSize,             /* Size of the open journal file in bytes */
   u32 *pNRec,                  /* OUT: Value read from the nRec field */
-  u32 *pDbSize                 /* OUT: Value of original database size field */
+  u32 *pDbSize,                /* OUT: Value of original database size field */
+  u32 *pPageSize               /* OUT: Page-size (set for first header only) */
 ){
   int rc;                      /* Return code */
   unsigned char aMagic[8];     /* A buffer to hold the magic header */
@@ -1719,13 +1724,7 @@ static int readJournalHdr(
       */
       return SQLITE_DONE;
     }
-
-    /* Update the page-size to match the value read from the journal.
-    ** Use a testcase() macro to make sure that malloc failure within
-    ** PagerSetPagesize() is tested.
-    */
-    rc = sqlite3PagerSetPagesize(pPager, &iPageSize, -1);
-    testcase( rc!=SQLITE_OK );
+    *pPageSize = iPageSize;
 
     /* Update the assumed sector-size to match the value used by
     ** the process that created this journal. If this journal was
@@ -2904,7 +2903,9 @@ static int pager_playback(Pager *pPager, int isHot){
   char *zSuper = 0;        /* Name of super-journal file if any */
   int needPagerReset;      /* True to reset page prior to first page rollback */
   int nPlayback = 0;       /* Total number of pages restored from journal */
-  u32 savedPageSize = pPager->pageSize;
+  u32 savedPageSize = pPager->pageSize;        /* Page-size to restore */
+  char *pSavedTmpSpace = pPager->pTmpSpace;    /* pTmpSpace to restore */
+  u32 szJrnlPage = savedPageSize;              /* Page-size of journal */
 
   /* Figure out how many records are in the journal.  Abort early if
   ** the journal is empty.
@@ -2944,14 +2945,34 @@ static int pager_playback(Pager *pPager, int isHot){
     ** it is corrupted, then a process must have failed while writing it.
     ** This indicates nothing more needs to be rolled back.
     */
-    rc = readJournalHdr(pPager, isHot, szJ, &nRec, &mxPg);
+    rc = readJournalHdr(pPager, isHot, szJ, &nRec, &mxPg, &szJrnlPage);
     if( rc!=SQLITE_OK ){
       if( rc==SQLITE_DONE ){
         rc = SQLITE_OK;
       }
       goto end_playback;
     }
 
+    /* If this is a hot journal with a page-size different from that of the
+    ** pager, switch to the page-size of the journal. This is undone before
+    ** this function returns. So that the old page-size can be restored 
+    ** without allocating memory (and so cannot fail), do not use
+    ** sqlite3PagerSetPagesize().  */
+    assert( isHot==0 || sqlite3PcacheRefCount(pPager->pPCache)==0 );
+    if( isHot && szJrnlPage!=(u32)pPager->pageSize ){
+      char *pNew = (char*)sqlite3PageMalloc(szJrnlPage+8);
+      if( pNew==0 ){
+        rc = SQLITE_NOMEM_BKPT;
+        goto end_playback;
+      }
+      assert( pPager->pTmpSpace==pSavedTmpSpace );
+      memset(pNew+szJrnlPage, 0, 8);
+      pager_reset(pPager);
+      pPager->pTmpSpace = pNew;
+      pPager->pageSize = szJrnlPage;
+      pPager->lckPgno = (Pgno)(PENDING_BYTE/szJrnlPage) + 1;
+    }
+
     /* If nRec is 0xffffffff, then this journal was created by a process
     ** working in no-sync mode. This means that the rest of the journal
     ** file consists of pages, there are no more journal headers. Compute
@@ -3033,9 +3054,19 @@ static int
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`assert_pager_state`
- 外部函数：`change`
- 外部函数：`hash`
- 外部函数：`headers`
- 外部函数：`int`
- 外部函数：`isOpen`
- 外部函数：`journalHdrOffset`
- 外部函数：`lock`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`only`
- 外部函数：`pagerUnlockAndRollback`
- 外部函数：`pager_pagehash`
- 外部函数：`pager_playback`
- 外部函数：`sqlite3BackupRestart`
- 外部函数：`sqlite3BeginBenignMalloc`
- 外部函数：`sqlite3BitvecSet`
- 外部函数：`sqlite3EndBenignMalloc`
- 外部函数：`sqlite3Get4byte`
- 外部函数：`sqlite3MallocZero`
- 外部函数：`sqlite3OsDeviceCharacteristics`
- 外部函数：`sqlite3OsFetch`
- 外部函数：`sqlite3OsFileControlHint`
- 外部函数：`sqlite3OsFileSize`
- 外部函数：`sqlite3OsRead`
- 外部函数：`sqlite3OsUnfetch`
- 外部函数：`sqlite3PageFree`
- 外部函数：`sqlite3PageMalloc`
- 外部函数：`sqlite3PcacheClear`
- 外部函数：`sqlite3PcacheDrop`
- 外部函数：`sqlite3PcacheFetch`
- 外部函数：`sqlite3PcacheFetchFinish`
- 外部函数：`sqlite3PcacheFetchStress`
- 外部函数：`sqlite3PcacheRefCount`
- 外部函数：`sqlite3PcacheRelease`
- 外部函数：`sqlite3PcacheSetPageSize`
- 外部函数：`sqlite3WalFindFrame`
- 外部函数：`sqlite3WalReadFrame`
- 外部函数：`state`
- 外部函数：`testcase`
- 外部函数：`void`
- 外部函数：`xFetch`
- 外部函数：`xOpen`
- 大写宏：`ACQUIRE_READONLY`
- 大写宏：`EIGHT_BYTE_ALIGNMENT`
- 大写宏：`ERROR`
- 大写宏：`EXCLUSIVE`
- 大写宏：`EXCLUSIVE_LOCK`
- 大写宏：`FCNTL_SIZE_HINT`
- 大写宏：`FETCH`
- 大写宏：`IOTRACE`
- 大写宏：`NULL`
- 大写宏：`OFF`
- 大写宏：`OPEN`
- 大写宏：`OUT`
- 大写宏：`PAGERID`
- 大写宏：`PAGERTRACE`
- 大写宏：`PAGER_ERROR`
- 大写宏：`PAGER_GET_NOCONTENT`
- 大写宏：`PAGER_GET_READONLY`
- 大写宏：`PAGER_GET_XXX`
- 大写宏：`PAGER_INCR`
- 大写宏：`PAGER_JOURNALMODE_`
- 大写宏：`PAGER_JOURNALMODE_MEMORY`
- 大写宏：`PAGER_JOURNALMODE_OFF`
- 大写宏：`PAGER_JOURNALMODE_WAL`
- 大写宏：`PAGER_SJ_PGNO`
- 大写宏：`PAGER_WRITER_CACHEMOD`
- 大写宏：`PAGER_WRITER_DBMOD`
- 大写宏：`PAGER_WRITER_FINISHED`
- 大写宏：`PAGER_WRITER_LOCKED`
- 大写宏：`PENDING_BYTE`
- 大写宏：`PENDING_LOCK`
- 大写宏：`PGHDR_MMAP`
- 大写宏：`PGIN`
- 大写宏：`READER`
- 大写宏：`RESERVED`
- 大写宏：`RESERVED_LOCK`
- 大写宏：`SHARED_LOCK`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_DONE`
- 大写宏：`SQLITE_ENABLE_SETLK_TIMEOUT`
- 大写宏：`SQLITE_FCNTL_DB_UNCHANGED`
- 大写宏：`SQLITE_FCNTL_MMAP_SIZE`
- 大写宏：`SQLITE_FULL`
- 大写宏：`SQLITE_IOCAP_BATCH_ATOMIC`
- 大写宏：`SQLITE_IOERR`
- 大写宏：`SQLITE_IOERR_NOMEM`
- 大写宏：`SQLITE_IOERR_SHORT_READ`
- 大写宏：`SQLITE_MAX_MMAP_SIZE`
- 大写宏：`SQLITE_MAX_PAGE_SIZE`
- 大写宏：`SQLITE_MAX_PGNO`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NOMEM_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_OMIT_WAL`
- 大写宏：`SQLITE_TEST`
- 大写宏：`SYNC_FULL`
- 大写宏：`SYNC_NORMAL`
- 大写宏：`TESTONLY`
- 大写宏：`UNKNOWN_LOCK`
- 大写宏：`UNUSED_PARAMETER`
- 大写宏：`VFS`
- 大写宏：`WAL`
- 大写宏：`WRITER_LOCKED`
- 大写宏：`ZERO`
- 外部类型：`Abort`
- 外部类型：`Acquired`
- 外部类型：`Add`
- 外部类型：`Adding`
- 外部类型：`Advance`
- 外部类型：`And`
- 外部类型：`Array`
- 外部类型：`Assumed`
- 外部类型：`At`
- 外部类型：`Bitvec`
- 外部类型：`Boolean`
- 外部类型：`But`
- 外部类型：`Byte`
- 外部类型：`Bytes`
- 外部类型：`Call`
- 外部类型：`Changes`
- 外部类型：`Check`
- 外部类型：`Class`
- 外部类型：`Compute`
- 外部类型：`Context`
- 外部类型：`Current`
- 外部类型：`Database`
- 外部类型：`DbPage`
- 外部类型：`Desired`
- 外部类型：`Do`
- 外部类型：`End`
- 外部类型：`Failure`
- 外部类型：`Figure`
- 外部类型：`File`
- 外部类型：`Flags`
- 外部类型：`Following`
- 外部类型：`For`
- 外部类型：`Frame`
- 外部类型：`From`
- 外部类型：`Function`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`InJournal`
- 外部类型：`It`
- 外部类型：`Its`
- 外部类型：`Journal`
- 外部类型：`List`
- 外部类型：`Loop`
- 外部类型：`Maximum`
- 外部类型：`Memory`
- 外部类型：`Name`
- 外部类型：`Never`
- 外部类型：`Nevertheless`
- 外部类型：`New`
- 外部类型：`Number`
- 外部类型：`Offset`
- 外部类型：`One`
- 外部类型：`Optimization`
- 外部类型：`Otherwise`
- 外部类型：`PCache`
- 外部类型：`PDbSize`
- 外部类型：`Page`
- 外部类型：`Pager`
- 外部类型：`PagerSavepoint`
- 外部类型：`Pages`
- 外部类型：`PgHdr`
- 外部类型：`Pgno`
- 外部类型：`Pointer`
- 外部类型：`Quasi`
- 外部类型：`Read`
- 外部类型：`Records`
- 外部类型：`Regardless`
- 外部类型：`Result`
- 外部类型：`Return`
- 外部类型：`Routine`
- 外部类型：`SQLite`
- 外部类型：`Sector`
- 外部类型：`See`
- 外部类型：`Set`
- 外部类型：`Since`
- 外部类型：`Size`
- 外部类型：`So`
- 外部类型：`State`
- 外部类型：`Super`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Total`
- 外部类型：`True`
- 外部类型：`Update`
- 外部类型：`Use`
- 外部类型：`Value`
- 外部类型：`Versions`
- 外部类型：`Wal`
- 外部类型：`Was`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-02cd48fe33` → 本草稿移入 `cases/defect/auto-sqlite-02cd48fe33/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
