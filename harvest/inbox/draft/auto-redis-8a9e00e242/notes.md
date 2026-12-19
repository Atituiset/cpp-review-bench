# auto-redis-8a9e00e242

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16516](https://github.com/redis/redis/pull/16516) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-19 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16516 (https://github.com/redis/redis/pull/16516)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16516 Fix module timers with delays above INT_MAX ms :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -10615,6 +10615,10 @@ long long aeTimer = -1; /* Main event loop (ae.c) timer identifier. */
 
 typedef void (*RedisModuleTimerProc)(RedisModuleCtx *ctx, void *data);
 
+/* A timer period is converted to microseconds, so cap it where that conversion
+ * still fits in a long long. That is about 292,000 years. */
+#define MODULE_TIMER_MAX_PERIOD_MS (LLONG_MAX / 1000)
+
 /* The timer descriptor, stored as value in the radix tree. */
 typedef struct RedisModuleTimer {
     RedisModule *module;                /* Module reference. */
@@ -10661,8 +10665,12 @@ int moduleTimerHandler(struct aeEventLoop *eventLoop, long long id, void *client
     }
     raxStop(&ri);
 
-    /* Reschedule the next timer or cancel it. */
+    /* Reschedule the next timer or cancel it. An aeTimeProc returns an int, so
+     * a delay above INT_MAX would wrap to a negative value, which fires again
+     * at once and spins the event loop. Return at most INT_MAX instead. Firing
+     * early is harmless: no timer is due yet, so we come back here and re-arm. */
     if (next_period <= 0) next_period = 1;
+    if (next_period > INT_MAX) next_period = INT_MAX;
     if (raxSize(Timers) > 0) {
         return next_period;
     } else {
@@ -10689,6 +10697,10 @@ RedisModuleTimerID RM_CreateTimer(RedisModuleCtx *ctx, mstime_t period, RedisMod
     timer->callback = callback;
     timer->data = data;
     timer->dbid = ctx->client ? ctx->client->db->id : 0;
+    /* A negative period would wrap the unsigned expiry time, so treat it as 0:
+     * the timer fires at once. */
+    if (period < 0) period = 0;
+    if (period > MODULE_TIMER_MAX_PERIOD_MS) period = MODULE_TIMER_MAX_PERIOD_MS;
     uint64_t expiretime = getMonotonicUs() + period * 1000;
     uint64_t key;
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`getMonotonicUs`
- 外部函数：`raxSize`
- 外部函数：`raxStop`
- 外部函数：`void`
- 外部类型：`Module`
- 外部类型：`RedisModule`
- 外部类型：`RedisModuleCtx`
- 外部类型：`RedisModuleTimer`
- 外部类型：`RedisModuleTimerProc`
- 外部类型：`Reschedule`
- 外部类型：`The`
- 外部类型：`Timers`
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

1. 完成上面检查清单后评论 `/case accept auto-redis-8a9e00e242` → 本草稿移入 `cases/defect/auto-redis-8a9e00e242/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
