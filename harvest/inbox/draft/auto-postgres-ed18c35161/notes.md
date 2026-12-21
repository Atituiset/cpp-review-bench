# auto-postgres-ed18c35161

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | postgres/postgres |
| 源 PR | [#523d2897d31fc5cd0f8555abba0ba250fd18ec5e](https://github.com/postgres/postgres/commit/523d2897d31fc5cd0f8555abba0ba250fd18ec5e) |
| 许可证 | PostgreSQL |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-21 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 104 |
| 编译错误数（gcc syntax-only） | 52（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #523d2897d31fc5cd0f8555abba0ba250fd18ec5e (https://github.com/postgres/postgres/commit/523d2897d31fc5cd0f8555abba0ba250fd18ec5e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 605；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 523d2897d31fc5cd0f8555abba0ba250fd18ec5e pg_receivewal: Fix resuming at the end of a historic timeline :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -589,31 +589,54 @@ ReceiveXlogStream(PGconn *conn, StreamCtl *stream)
 		appendPQExpBuffer(query, " %X/%08X TIMELINE %u",
 						  LSN_FORMAT_ARGS(stream->startpos),
 						  stream->timeline);
-		res = PQexec(conn, query->data);
+
+		if (!PQsendQuery(conn, query->data))
+		{
+			pg_log_error("could not send replication command \"%s\": %s",
+						 "START_REPLICATION", PQerrorMessage(conn));
+			destroyPQExpBuffer(query);
+			return false;
+		}
 		destroyPQExpBuffer(query);
-		if (PQresultStatus(res) != PGRES_COPY_BOTH)
+
+		/*
+		 * The server normally enters COPY mode to stream WAL.  At the end of
+		 * a historic timeline, it instead sends the next timeline's
+		 * information followed by CommandComplete without entering COPY mode.
+		 * Read the first result to determine which case to handle.
+		 */
+		res = PQgetResult(conn);
+		if (PQresultStatus(res) == PGRES_COPY_BOTH)
+		{
+			PQclear(res);
+
+			/* Stream the WAL */
+			res = HandleCopyStream(conn, stream, &stoppos);
+			if (res == NULL)
+				goto error;
+		}
+		else if (PQresultStatus(res) == PGRES_TUPLES_OK)
+		{
+			/* No WAL was streamed on this timeline. */
+			stoppos = stream->startpos;
+		}
+		else
 		{
 			pg_log_error("could not send replication command \"%s\": %s",
 						 "START_REPLICATION", PQresultErrorMessage(res));
 			PQclear(res);
 			return false;
 		}
-		PQclear(res);
-
-		/* Stream the WAL */
-		res = HandleCopyStream(conn, stream, &stoppos);
-		if (res == NULL)
-			goto error;
 
 		/*
 		 * Streaming finished.
 		 *
 		 * There are two possible reasons for that: a controlled shutdown, or
 		 * we reached the end of the current timeline. In case of
 		 * end-of-timeline, the server sends a result set after Copy has
-		 * finished, containing information about the next timeline. Read
-		 * that, and restart streaming from the next timeline. In case of
-		 * controlled shutdown, stop here.
+		 * finished (or without entering Copy), containing information about
+		 * the next timeline. Read that, and restart streaming from the next
+		 * timeline. In case of controlled shutdown, stop here.
 		 */
 		if (PQresultStatus(res) == PGRES_TUPLES_OK)
 		{
@@ -660,6 +683,16 @@ ReceiveXlogStream(PGconn *conn, StreamCtl *stream)
 			}
 			PQclear(res);
 
+			/* Verify that there are no more results. */
+			res = PQgetResult(conn);
+			if (res != NULL)
+			{
+				pg_log_error("unexpected result after CommandComplete: %s",
+							 PQerrorMessage(conn));
+				PQclear(res);
+				goto error;
+			}
+
 			/*
 			 * Loop back to start streaming from the new timeline. Always
 			 * start streaming at the beginning of a segment.
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`appendPQExpBuffer`
- 外部函数：`close`
- 外部函数：`destroyPQExpBuffer`
- 外部函数：`existsfile`
- 外部函数：`exit`
- 外部函数：`feGetCurrentTimestamp`
- 外部函数：`feTimestampDifference`
- 外部函数：`feTimestampDifferenceExceeds`
- 外部函数：`fe_recvint64`
- 外部函数：`fe_sendint64`
- 外部函数：`field`
- 外部函数：`get_file_name`
- 外部函数：`get_file_size`
- 外部函数：`ngettext`
- 外部函数：`open_for_write`
- 外部函数：`pg_fatal`
- 外部函数：`pg_free`
- 外部函数：`pg_log_error`
- 外部函数：`pg_log_info`
- 外部函数：`s`
- 外部函数：`segment`
- 外部函数：`select`
- 外部函数：`snprintf`
- 外部函数：`stream_stop`
- 外部函数：`strlcpy`
- 外部函数：`sync`
- 外部函数：`write`
- 大写宏：`CLOSE_NORMAL`
- 大写宏：`CLOSE_NO_RENAME`
- 大写宏：`CLOSE_UNLINK`
- 大写宏：`COPY`
- 大写宏：`EINTR`
- 大写宏：`ENOSPC`
- 大写宏：`FD_ISSET`
- 大写宏：`FD_SET`
- 大写宏：`FD_ZERO`
- 大写宏：`LSN_FORMAT_ARGS`
- 大写宏：`MAXPGPATH`
- 大写宏：`NULL`
- 大写宏：`PGINVALID_SOCKET`
- 大写宏：`PGRES_COPY_BOTH`
- 大写宏：`PGRES_COPY_IN`
- 大写宏：`PGRES_TUPLES_OK`
- 大写宏：`PG_COMPRESSION_NONE`
- 大写宏：`START_REPLICATION`
- 大写宏：`TIMELINE`
- 大写宏：`WAL`
- 外部类型：`Already`
- 外部类型：`Also`
- 外部类型：`Always`
- 外部类型：`Anything`
- 外部类型：`Calculate`
- 外部类型：`Caller`
- 外部类型：`Check`
- 外部类型：`Compressed`
- 外部类型：`Copy`
- 外部类型：`CopyData`
- 外部类型：`Did`
- 外部类型：`Done`
- 外部类型：`Error`
- 外部类型：`Extract`
- 外部类型：`File`
- 外部类型：`Got`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`InvalidXLogRecPtr`
- 外部类型：`Loop`
- 外部类型：`Mark`
- 外部类型：`More`
- 外部类型：`No`
- 外部类型：`Note`
- 外部类型：`Now`
- 外部类型：`Once`
- 外部类型：`Open`
- 外部类型：`PGconn`
- 外部类型：`PGresult`
- 外部类型：`Parse`
- 外部类型：`Potential`
- 外部类型：`Potentially`
- 外部类型：`PqReplMsg_Keepalive`
- 外部类型：`PqReplMsg_StandbyStatusUpdate`
- 外部类型：`PqReplMsg_WALData`
- 外部类型：`Process`
- 外部类型：`Read`
- 外部类型：`Return`
- 外部类型：`Send`
- 外部类型：`Stream`
- 外部类型：`StreamCtl`
- 外部类型：`Streaming`
- 外部类型：`The`
- 外部类型：`There`
- 外部类型：`This`
- 外部类型：`Time`
- 外部类型：`TimestampTz`
- 外部类型：`Try`
- 外部类型：`Verify`
- 外部类型：`WALData`
- 外部类型：`Wait`
- 外部类型：`WalSegSz`
- 外部类型：`Walfile`
- 外部类型：`We`
- 外部类型：`When`
- 外部类型：`Write`
- 外部类型：`XLogRecPtr`
- 外部类型：`XLogSegNo`
- 外部类型：`pgoff_t`
- 外部类型：`ssize_t`
- 外部类型：`timeval`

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

1. 完成上面检查清单后评论 `/case accept auto-postgres-ed18c35161` → 本草稿移入 `cases/defect/auto-postgres-ed18c35161/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
