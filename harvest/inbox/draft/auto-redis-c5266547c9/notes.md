# auto-redis-c5266547c9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16351](https://github.com/redis/redis/pull/16351) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 11（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16351 (https://github.com/redis/redis/pull/16351)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 4781；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16351 Fix stream idle times for entries delivered far in the past or in the future :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2233,6 +2233,18 @@ static inline int streamReplyMaxsizeReached(client *c, long long maxsize, size_t
     return maxsize && emitted > 0 && c->net_output_bytes_curr_cmd >= (size_t)maxsize;
 }
 
+/* Return the milliseconds elapsed from 't' to 'now', or 0 if 't' is not in
+ * the past. 't' is later than 'now' after the wall clock goes back. The RDB
+ * loader rejects negative times, but the difference is still saturated at
+ * LLONG_MAX, so it can never overflow. */
+static inline mstime_t streamElapsedTime(mstime_t now, mstime_t t) {
+    mstime_t elapsed;
+    if (t >= now) return 0;
+    /* t < now, so the subtraction can only overflow upwards. */
+    if (sub_overflow_ll(now, t, &elapsed)) return LLONG_MAX;
+    return elapsed;
+}
+
 /* Send the stream items in the specified range to the client 'c'. The range
  * the client will receive is between start and end inclusive, if 'count' is
  * non zero, no more than 'count' elements are sent.
@@ -2359,7 +2371,7 @@ size_t streamReplyWithRange(client *c, stream *s, streamReplyRangeArgs *args) {
             /* Capture next pointer BEFORE modifications (pelListUpdate may reorder) */
             streamNACK *next = nack->pel_next;
             
-            uint64_t idle = cmd_time_snapshot - nack->delivery_time;
+            uint64_t idle = streamElapsedTime(cmd_time_snapshot, nack->delivery_time);
             if (idle < (uint64_t)min_idle_time) break;
 
             if (streamReplyMaxsizeReached(c, maxsize, emitted_before + arraylen))
@@ -3311,7 +3323,7 @@ void xreadCommand(client *c) {
                         min_pel_delivery_time = nack->delivery_time;
                     }
 
-                    uint64_t idle = commandTimeSnapshot() - nack->delivery_time;
+                    uint64_t idle = streamElapsedTime(commandTimeSnapshot(), nack->delivery_time);
                     if (idle >= (uint64_t)min_idle_time) {
                         serve_claimed = 1;
                     }
@@ -4753,7 +4765,7 @@ void xpendingCommand(client *c) {
             streamNACK *nack = ri.data;
 
             if (nack->consumer && minidle) {
-                mstime_t this_idle = now - nack->delivery_time;
+                mstime_t this_idle = streamElapsedTime(now, nack->delivery_time);
                 if (this_idle < minidle) continue;
             }
 
@@ -4777,8 +4789,7 @@ void xpendingCommand(client *c) {
             /* Milliseconds elapsed since last delivery (-1 if unowned / NACKed). */
             mstime_t elapsed;
             if (nack->consumer) {
-                elapsed = now - nack->delivery_time;
-                if (elapsed < 0) elapsed = 0;
+                elapsed = streamElapsedTime(now, nack->delivery_time);
             } else {
                 elapsed = -1;
             }
@@ -4918,7 +4929,7 @@ void xclaimCommand(client *c) {
             if (getLongLongFromObjectOrReply(c,c->argv[j],&deliverytime,
                 "Invalid IDLE option argument for XCLAIM")
                 != C_OK) goto cleanup;
-            deliverytime = now - deliverytime;
+            deliverytime = deliverytime < 0 ? now : now - deliverytime;
         } else if (!strcasecmp(opt,"TIME") && moreargs) {
             j++;
             if (getLongLongFromObjectOrReply(c,c->argv[j],&deliverytime,
@@ -5029,7 +5040,7 @@ void xclaimCommand(client *c) {
              * case there was no pre-existing entry and minidle should
              * be ignored, but in that case nack->consumer is NULL. */
             if (nack->consumer && minidle) {
-                mstime_t this_idle = now - nack->delivery_time;
+                mstime_t this_idle = streamElapsedTime(now, nack->delivery_time);
                 if (this_idle < minidle) continue;
             }
 
@@ -5312,7 +5323,7 @@ void xautoclaimCommand(client *c) {
         }
 
         if (nack->consumer && minidle) {
-            mstime_t this_idle = now - nack->delivery_time;
+            mstime_t this_idle = streamElapsedTime(now, nack->delivery_time);
         
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`addReplyMapLen`
- 外部函数：`commandTimeSnapshot`
- 外部函数：`delivery`
- 外部函数：`getLongLongFromObjectOrReply`
- 外部函数：`memcmp`
- 外部函数：`modifications`
- 外部函数：`raxNext`
- 外部函数：`raxSeek`
- 外部函数：`strcasecmp`
- 大写宏：`BEFORE`
- 大写宏：`C_OK`
- 大写宏：`FORCE`
- 大写宏：`IDLE`
- 大写宏：`NULL`
- 大写宏：`TIME`
- 大写宏：`XCLAIM`
- 外部类型：`Capture`
- 外部类型：`Invalid`
- 外部类型：`Milliseconds`
- 外部类型：`NACKed`
- 外部类型：`Note`
- 外部类型：`Send`
- 外部类型：`The`
- 外部类型：`mstime_t`
- 外部类型：`size_t`
- 外部类型：`uint64_t`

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

1. 完成上面检查清单后评论 `/case accept auto-redis-c5266547c9` → 本草稿移入 `cases/defect/auto-redis-c5266547c9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
