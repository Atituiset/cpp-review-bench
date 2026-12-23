# auto-sqlite-11fe2997bd

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#4f2185f595b57b2c003b2420b8bd225ea8905c81](https://github.com/sqlite/sqlite/commit/4f2185f595b57b2c003b2420b8bd225ea8905c81) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-23 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 46 |
| 编译错误数（gcc syntax-only） | 50（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #4f2185f595b57b2c003b2420b8bd225ea8905c81 (https://github.com/sqlite/sqlite/commit/4f2185f595b57b2c003b2420b8bd225ea8905c81)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 2302；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 4f2185f595b57b2c003b2420b8bd225ea8905c81 A sqlite3_rsync without --continuous now has the same time limits during the copy as --continuous, when both sides use p :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -69,7 +69,7 @@ struct SQLiteRsync {
   u8 bWalOnly;             /* Require WAL mode */
   u8 bWatch;               /* Keep running and send changes as they occur */
   u8 bSynced;              /* A whole copy was sent, or committed */
-  u8 bFirstCopy;           /* Replica: -c deadlines during the first copy */
+  u8 bFirstCopy;           /* Replica: deadlines during the first copy */
   sqlite3_uint64 nOut;     /* Bytes transmitted */
   sqlite3_uint64 nIn;      /* Bytes received */
   unsigned int nPage;      /* Total number of pages in the database */
@@ -1588,10 +1588,14 @@ static void watchSignal(int sig){
 ** replica side waits this long at most for each message from the origin,
 ** which sends an empty ORIGIN_MSG every tenth of this time while it
 ** checks hashes, the first one at once.  The replica does not answer
-** these, as it does not yet hold a copy, but the first one tells it that
-** the origin runs --continuous: the replica side is not given the
-** option, so that an older replica can still refuse it with a clear
-** message.
+** these, as it does not yet hold a copy, but the first one tells it to
+** start its own deadline: the replica side is not given --continuous,
+** so that an older replica can still refuse it with a clear message.
+**
+** A sync without --continuous has the same first-copy deadlines, when
+** both sides speak protocol 3.  A protocol 2 replica (3.55.0 and
+** earlier) reports an empty ORIGIN_MSG as an error, so with one there
+** are no keep-alives and no deadlines.
 **
 ** A deadline ends the process with a message, as a blocked read or write
 ** cannot be ended any other way.  On Unix it is alarm() and SIGALRM.  On
@@ -1657,7 +1661,7 @@ static unsigned int watchSendTimeout(SQLiteRsync *p, unsigned int nNew){
 }
 
 /*
-** On the replica side, with --continuous, start (bOn true) or cancel
+** On the replica side, once deadlines apply, start (bOn true) or cancel
 ** (bOn false) the deadline for the next data from the origin.  It is
 ** cancelled while the replica side is busy with work of its own that
 ** might take a while, such as hashing or a large COMMIT.
@@ -2243,7 +2247,7 @@ static void originSide(SQLiteRsync *p){
   sqlite3_stmt *pCkHash = 0;            /* Verify hash on a single page */
   sqlite3_stmt *pCkHashN = 0;           /* Verify a multi-page hash */
   sqlite3_stmt *pInsHash = 0;           /* Record a bad hash */
-  int bTimed = 0;                       /* 1: -c first copy, 2: after END */
+  int bTimed = 0;                       /* 1: first copy, 2: after END */
   unsigned int nTimeout = 0;            /* Seconds for -c deadlines */
   sqlite3_int64 msBeat = 0;             /* Milliseconds between keep-alives */
   sqlite3_int64 tmWrote = 0;            /* When a keep-alive was last sent */
@@ -2299,9 +2303,11 @@ static void originSide(SQLiteRsync *p){
       p->szPage = szPg;
       lockBytePage = (1<<30)/szPg + 1;
     }
-    if( p->bWatch && p->nErr==0 ){
-      /* The read transaction prevents a WAL reset, so do not wait for
-      ** ever on a replica that stops during the first copy */
+    if( (p->bWatch || p->iProtocol>=3) && p->nErr==0 ){
+      /* Do not wait for ever on a replica that stops during the copy
+      ** (with -c, the read transaction also prevents a WAL reset).
+      ** A protocol 2 replica knows no keep-alives, so a plain sync with
+      ** one has no deadlines, as before. */
       nTimeout = watchTimeout(p);
       msBeat = (nTimeout>=10 ? 100 : 250)*(sqlite3_int64)nTimeout;
       tmWrote = currentTime() - msBeat;   /* The first one at once */
@@ -2317,15 +2323,14 @@ static void originSide(SQLiteRsync *p){
   
   /* Respond to message from the replica */
   while( p->nErr<=p->nWrErr && (c = readByte(p))!=EOF && c!=REPLICA_END ){
-    if( bTimed==1 && p->nErr==0
+    if( bTimed==1 && p->nErr==0 && p->iProtocol>=3
      && (c==REPLICA_HASH || c==REPLICA_CONFIG || c==REPLICA_READY)
      && currentTime()-tmWrote>=msBeat
     ){
       /* Whil
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`currentTime`
- 外部函数：`fclose`
- 外部函数：`fflush`
- 外部函数：`fgetc`
- 外部函数：`fopen`
- 外部函数：`fprintf`
- 外部函数：`fputc`
- 外部函数：`fwrite`
- 外部函数：`putc`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`start`
- 外部函数：`strlen`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vfprintf`
- 外部函数：`watchAlarm`
- 外部函数：`watchAlarmText`
- 大写宏：`BOOLEAN`
- 大写宏：`CALLBACK`
- 大写宏：`COMMIT`
- 大写宏：`DWORD`
- 大写宏：`END`
- 大写宏：`EOF`
- 大写宏：`FILE`
- 大写宏：`PVOID`
- 大写宏：`SIGALRM`
- 大写宏：`STD_ERROR_HANDLE`
- 大写宏：`VOID`
- 大写宏：`WAL`
- 外部类型：`Bytes`
- 外部类型：`Error`
- 外部类型：`Hash`
- 外部类型：`Informational`
- 外部类型：`Initial`
- 外部类型：`It`
- 外部类型：`Keep`
- 外部类型：`Milliseconds`
- 外部类型：`On`
- 外部类型：`One`
- 外部类型：`Read`
- 外部类型：`Record`
- 外部类型：`Replica`
- 外部类型：`Report`
- 外部类型：`Require`
- 外部类型：`Respond`
- 外部类型：`SQLiteRsync`
- 外部类型：`Seconds`
- 外部类型：`The`
- 外部类型：`Total`
- 外部类型：`Unix`
- 外部类型：`Verify`
- 外部类型：`When`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-11fe2997bd` → 本草稿移入 `cases/defect/auto-sqlite-11fe2997bd/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
