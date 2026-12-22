# auto-postgres-c5f4c77629

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#f2294f88dc0b0395c41affb2323d373ca18e3111](https://github.com/postgres/postgres/commit/f2294f88dc0b0395c41affb2323d373ca18e3111) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 167 |
| 编译错误数（gcc syntax-only） | 64（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f2294f88dc0b0395c41affb2323d373ca18e3111 (https://github.com/postgres/postgres/commit/f2294f88dc0b0395c41affb2323d373ca18e3111)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 2639；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f2294f88dc0b0395c41affb2323d373ca18e3111 Call BufferLockUnlock() directly where the buffer descriptor is already known :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2636,7 +2636,7 @@ GetVictimBuffer(BufferAccessStrategy strategy, IOContext io_context)
 
 		/* OK, do the I/O */
 		FlushBuffer(buf_hdr, NULL, IOOBJECT_RELATION, io_context);
-		LockBuffer(buf, BUFFER_LOCK_UNLOCK);
+		BufferLockUnlock(buf, buf_hdr);
 
 		ScheduleBufferTagForWriteback(&BackendWritebackContext, io_context,
 									  &buf_hdr->tag);
@@ -6765,7 +6765,7 @@ LockBufferForCleanup(Buffer buffer)
 		if (buf_state & BM_PIN_COUNT_WAITER)
 		{
 			UnlockBufHdr(bufHdr);
-			LockBuffer(buffer, BUFFER_LOCK_UNLOCK);
+			BufferLockUnlock(buffer, bufHdr);
 			elog(ERROR, "multiple backends attempting to wait for pincount 1");
 		}
 		bufHdr->wait_backend_pgprocno = MyProcNumber;
@@ -6796,7 +6796,7 @@ LockBufferForCleanup(Buffer buffer)
 		}
 
 		UnlockBufHdr(bufHdr);
-		LockBuffer(buffer, BUFFER_LOCK_UNLOCK);
+		BufferLockUnlock(buffer, bufHdr);
 
 		/* Wait to be signaled by UnpinBuffer() */
 		if (InHotStandby)
@@ -6964,7 +6964,7 @@ ConditionalLockBufferForCleanup(Buffer buffer)
 
 	/* Failed, so release the lock */
 	UnlockBufHdr(bufHdr);
-	LockBuffer(buffer, BUFFER_LOCK_UNLOCK);
+	BufferLockUnlock(buffer, bufHdr);
 	return false;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`buffer`
- 外部函数：`convenient`
- 外部函数：`elog`
- 外部函数：`ereport`
- 外部函数：`errcontext`
- 外部函数：`faster`
- 外部函数：`finish_spin_delay`
- 外部函数：`flush`
- 外部函数：`init_local_spin_delay`
- 外部函数：`issue`
- 外部函数：`likely`
- 外部函数：`memset`
- 外部函数：`neighbouring`
- 外部函数：`perform_spin_delay`
- 外部函数：`pg_atomic_fetch_or_u64`
- 外部函数：`pg_atomic_read_u64`
- 外部函数：`pg_flush_data`
- 外部函数：`pgaio_have_staged`
- 外部函数：`pgaio_submit_staged`
- 外部函数：`pgaio_wref_clear`
- 外部函数：`pgaio_wref_valid`
- 外部函数：`pgaio_wref_wait`
- 外部函数：`pgstat_count_io_op_time`
- 外部函数：`pgstat_prepare_io_time`
- 外部函数：`refcount_delete_item`
- 外部函数：`refcount_insert`
- 外部函数：`refcount_lookup`
- 外部函数：`rejected`
- 外部函数：`relpathperm`
- 外部函数：`reserved`
- 外部函数：`smgropen`
- 外部函数：`smgrwrite`
- 外部函数：`smgrwriteback`
- 外部函数：`sort_pending_writebacks`
- 外部函数：`writes`
- 大写宏：`AIO`
- 大写宏：`BAS_BULKREAD`
- 大写宏：`BLCKSZ`
- 大写宏：`BM_CHECKPOINT_NEEDED`
- 大写宏：`BM_DIRTY`
- 大写宏：`BM_IO_ERROR`
- 大写宏：`BM_IO_IN_PROGRESS`
- 大写宏：`BM_LOCKED`
- 大写宏：`BM_PERMANENT`
- 大写宏：`BM_PIN_COUNT_WAITER`
- 大写宏：`BM_VALID`
- 大写宏：`BUFFER_IO_ALREADY_DONE`
- 大写宏：`BUFFER_IO_IN_PROGRESS`
- 大写宏：`BUFFER_IO_READY_FOR_IO`
- 大写宏：`BUFFER_LOCK_EXCLUSIVE`
- 大写宏：`BUFFER_LOCK_SHARE_EXCLUSIVE`
- 大写宏：`BUFFER_LOCK_UNLOCK`
- 大写宏：`BUF_STATE_GET_REFCOUNT`
- 大写宏：`BULKREAD`
- 大写宏：`BULKWRITE`
- 大写宏：`ERROR`
- 大写宏：`INVALID_PROC_NUMBER`
- 大写宏：`IOCONTEXT`
- 大写宏：`IOCONTEXT_NORMAL`
- 大写宏：`IOOBJECT_RELATION`
- 大写宏：`IOOP_WRITE`
- 大写宏：`IOOP_WRITEBACK`
- 大写宏：`IO_DIRECT_DATA`
- 大写宏：`LSN`
- 大写宏：`NULL`
- 大写宏：`TRACE_POSTGRESQL_BUFFER_FLUSH_DONE`
- 大写宏：`TRACE_POSTGRESQL_BUFFER_FLUSH_START`
- 大写宏：`VACUUM`
- 大写宏：`WAIT_EVENT_BUFFER_IO`
- 大写宏：`WAL`
- 大写宏：`WRITEBACK_MAX_PENDING_FLUSHES`
- 大写宏：`XLOG`
- 外部类型：`AMs`
- 外部类型：`Acquire`
- 外部类型：`Add`
- 外部类型：`All`
- 外部类型：`Already`
- 外部类型：`Always`
- 外部类型：`Another`
- 外部类型：`As`
- 外部类型：`Assume`
- 外部类型：`BackendWritebackContext`
- 外部类型：`Better`
- 外部类型：`Block`
- 外部类型：`Buffer`
- 外部类型：`BufferBlocks`
- 外部类型：`BufferDesc`
- 外部类型：`BufferLockMode`
- 外部类型：`BufferTag`
- 外部类型：`But`
- 外部类型：`By`
- 外部类型：`Check`
- 外部类型：`Clear`
- 外部类型：`Coalesce`
- 外部类型：`ConditionVariable`
- 外部类型：`Copy`
- 外部类型：`CurrentResourceOwner`
- 外部类型：`Ensure`
- 外部类型：`ErrorContextCallback`
- 外部类型：`Even`
- 外部类型：`Executing`
- 外部类型：`Failed`
- 外部类型：`Find`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Force`
- 外部类型：`How`
- 外部类型：`However`
- 外部类型：`IOContext`
- 外部类型：`IOObject`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`InHotStandby`
- 外部类型：`InvalidBuffer`
- 外部类型：`Is`
- 外部类型：`It`
- 外部类型：`Join`
- 外部类型：`LSNs`
- 外部类型：`Mark`
- 外部类型：`Most`
- 外部类型：`Move`
- 外部类型：`MyProcNumber`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`Once`
- 外部类型：`Only`
- 外部类型：`Page`
- 外部类型：`Peek`
- 外部类型：`PendingWriteback`
- 外部类型：`Perform`
- 外部类型：`PgAioWaitRef`
- 外部类型：`Pop`
- 外部类型：`PrivateRefCountArray`
- 外部类型：`PrivateRefCountArrayKeys`
- 外部类型：`PrivateRefCountClock`
- 外部类型：`PrivateRefCountData`
- 外部类型：`PrivateRefCountEntry`
- 外部类型：`PrivateRefCountEntryLast`
- 外部类型：`PrivateRefCountHash`
- 外部类型：`PrivateRefCountOverflowed`
- 外部类型：`RelFileLocator`
- 外部类型：`ReservedRefCountSlot`
- 外部类型：`Retry`
- 外部类型：`SMgrRelation`
- 外部类型：`Save`
- 外部类型：`Setup`
- 外部类型：`Should`
- 外部类型：`Size`
- 外部类型：`SpinDelayStatus`
- 外部类型：`StartBufferIO`
- 外部类型：`StartBufferIOResult`
- 外部类型：`Support`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`To`
- 外部类型：`Try`
- 外部类型：`Update`
- 外部类型：`Use`
- 外部类型：`Wait`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Whereas`
- 外部类型：`While`
- 外部类型：`With`
- 外部类型：`WritebackContext`
- 外部类型：`XLogGetFakeLSN`
- 外部类型：`XLogRecPtr`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-c5f4c77629` → 本草稿移入 `cases/defect/auto-postgres-c5f4c77629/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
