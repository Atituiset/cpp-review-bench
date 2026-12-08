# auto-redis-16232d2609

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16485](https://github.com/redis/redis/pull/16485) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 75 |
| 编译错误数（gcc syntax-only） | 64（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16485 (https://github.com/redis/redis/pull/16485)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 2060；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16485 Redis 8.12.2 :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2046,6 +2046,19 @@ const char *sentinelHandleConfiguration(char **argv, int argc) {
     return NULL;
 }
 
+/* Append the address this Sentinel announces for 'a' to dest, as a single
+ * config file argument. When hostnames are announced the address is the string
+ * the instance was created from, kept verbatim even if it does not resolve.
+ * Remote instances provide that string, in a hello message and in the replicas
+ * a master lists in INFO, so it can contain anything. */
+static sds sentinelSdscatConfigAddr(sds dest, const sentinelAddr *a) {
+    sds addr = sdsnew(announceSentinelAddr(a));
+
+    dest = sentinelSdscatConfigArg(dest, addr);
+    sdsfree(addr);
+    return dest;
+}
+
 /* Implements CONFIG REWRITE for "sentinel" option.
  * This is used not just to rewrite the configuration given by the user
  * (the configured masters) but also in order to retain the state of
@@ -2056,8 +2069,11 @@ void rewriteConfigSentinelOption(struct rewriteConfigState *state) {
     dictEntry *de;
     sds line;
 
-    /* sentinel unique ID. */
-    line = sdscatprintf(sdsempty(), "sentinel myid %s", sentinel.myid);
+    /* sentinel unique ID. The "myid" option takes any string of
+     * CONFIG_RUN_ID_SIZE characters, so an ID set by hand can need quoting. */
+    sds myid = sdsnew(sentinel.myid);
+    line = sentinelSdscatConfigArg(sdsnew("sentinel myid "), myid);
+    sdsfree(myid);
     rewriteConfigRewriteLine(state,"sentinel myid",line,1);
 
     /* sentinel deny-scripts-reconfig. */
@@ -2101,9 +2117,9 @@ void rewriteConfigSentinelOption(struct rewriteConfigState *state) {
          * Only quoted if it contains characters requiring escaping. */
         sds qname = sentinelSdscatConfigArg(sdsempty(), master->name);
 
-        line = sdscatprintf(sdsempty(),"sentinel monitor %s %s %d %d",
-            qname, announceSentinelAddr(master_addr), master_addr->port,
-            master->quorum);
+        line = sdscatprintf(sdsempty(),"sentinel monitor %s ", qname);
+        line = sentinelSdscatConfigAddr(line, master_addr);
+        line = sdscatprintf(line," %d %d", master_addr->port, master->quorum);
         rewriteConfigRewriteLine(state,"sentinel monitor",line,1);
         /* rewriteConfigMarkAsProcessed is handled after the loop */
 
@@ -2205,9 +2221,9 @@ void rewriteConfigSentinelOption(struct rewriteConfigState *state) {
              * we use the old master address instead. */
             if (sentinelAddrOrHostnameEqual(slave_addr,master_addr))
                 slave_addr = master->addr;
-            line = sdscatprintf(sdsempty(),
-                "sentinel known-replica %s %s %d",
-                qname, announceSentinelAddr(slave_addr), slave_addr->port);
+            line = sdscatprintf(sdsempty(),"sentinel known-replica %s ", qname);
+            line = sentinelSdscatConfigAddr(line, slave_addr);
+            line = sdscatprintf(line," %d", slave_addr->port);
             /* try to replace any known-slave option first if found */
             if (rewriteConfigRewriteLine(state, "sentinel known-slave", sdsdup(line), 0) == 0) {
                 rewriteConfigRewriteLine(state, "sentinel known-replica", line, 1);
@@ -2223,9 +2239,12 @@ void rewriteConfigSentinelOption(struct rewriteConfigState *state) {
         while((de = dictNext(&di2)) != NULL) {
             ri = dictGetVal(de);
             if (ri->runid == NULL) continue;
-            line = sdscatprintf(sdsempty(),
-                "sentinel known-sentinel %s %s %d %s",
-                qname, announceSentinelAddr(ri->addr), ri->addr->port, ri->runid);
+            /* The address and the run ID are what the other Sentinel said
+             * about itself in a hello message. */
+            line = sdscatprintf(sdsempty(),"sentinel known-sentinel %s ", qname);
+            line = sentinelSdscatConfigAddr(line, ri->addr);
+            line = sdscatprintf(line," %d ", ri->addr->port);
+            line = sentinelSdscatConfigArg(line, ri->runid);
             rewr
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`atoi`
- 外部函数：`dictFetchValue`
- 外部函数：`dictGetVal`
- 外部函数：`dictNext`
- 外部函数：`link`
- 外部函数：`ping`
- 外部函数：`rewriteConfigRewriteLine`
- 外部函数：`sdscatprintf`
- 外部函数：`sdscatrepr`
- 外部函数：`sdscatsds`
- 外部函数：`sdsdup`
- 外部函数：`sdsempty`
- 外部函数：`sdsfree`
- 外部函数：`sdslen`
- 外部函数：`sdsneedsrepr`
- 外部函数：`sdsnew`
- 外部函数：`sentinelReportTLSIdentityMismatch`
- 外部函数：`sentinelTLSVerifyCallback`
- 外部函数：`strcasecmp`
- 外部函数：`strcmp`
- 大写宏：`AUTH`
- 大写宏：`CONFIG`
- 大写宏：`INFO`
- 大写宏：`NULL`
- 大写宏：`REWRITE`
- 大写宏：`SENTINEL`
- 大写宏：`SENTINEL_FAILOVER_STATE_`
- 大写宏：`SLAVE`
- 大写宏：`SLAVEOF`
- 大写宏：`SRI_`
- 大写宏：`SRI_SENTINEL`
- 大写宏：`TLS`
- 大写宏：`X509`
- 外部类型：`ACLs`
- 外部类型：`Always`
- 外部类型：`Commands`
- 外部类型：`Configuration`
- 外部类型：`Consider`
- 外部类型：`Epoch`
- 外部类型：`Failover`
- 外部类型：`First`
- 外部类型：`For`
- 外部类型：`Hiredis`
- 外部类型：`Hostname`
- 外部类型：`How`
- 外部类型：`Idle`
- 外部类型：`If`
- 外部类型：`Implements`
- 外部类型：`Last`
- 外部类型：`Link`
- 外部类型：`Master`
- 外部类型：`Max`
- 外部类型：`Non`
- 外部类型：`Number`
- 外部类型：`Objectively`
- 外部类型：`Only`
- 外部类型：`Other`
- 外部类型：`Password`
- 外部类型：`Promoted`
- 外部类型：`Pub`
- 外部类型：`Replica`
- 外部类型：`Reported`
- 外部类型：`Role`
- 外部类型：`Run`
- 外部类型：`Scripts`
- 外部类型：`See`
- 外部类型：`Sentinel`
- 外部类型：`Sentinels`
- 外部类型：`Slave`
- 外部类型：`Slaves`
- 外部类型：`Sub`
- 外部类型：`Subjectively`
- 外部类型：`That`
- 外部类型：`This`
- 外部类型：`Time`
- 外部类型：`Unknown`
- 外部类型：`Username`
- 外部类型：`We`
- 外部类型：`mstime_t`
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

1. 完成上面检查清单后评论 `/case accept auto-redis-16232d2609` → 本草稿移入 `cases/defect/auto-redis-16232d2609/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
