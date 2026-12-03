# auto-redis-bdfa670da4

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16351](https://github.com/redis/redis/pull/16351) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 42 |
| 编译错误数（gcc syntax-only） | 36（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16351 (https://github.com/redis/redis/pull/16351)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16351 Fix stream idle times for entries delivered far in the past or in the future :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4361,6 +4361,13 @@ robj *rdbLoadObject(int rdbtype, rio *rdb, sds key, int dbid, int rdbver, int *e
                     decrRefCount(o);
                     return NULL;
                 }
+                /* The server never sets a negative delivery time. */
+                if (nack->delivery_time < 0) {
+                    rdbReportCorruptRDB("Stream PEL entry with a negative delivery time");
+                    streamFreeNACK(s, nack);
+                    decrRefCount(o);
+                    return NULL;
+                }
                 if (!raxTryInsert(cgroup->pel,rawid,sizeof(rawid),nack,NULL)) {
                     rdbReportCorruptRDB("Duplicated global PEL entry "
                                             "loading stream consumer group");
@@ -4404,6 +4411,11 @@ robj *rdbLoadObject(int rdbtype, rio *rdb, sds key, int dbid, int rdbver, int *e
                     decrRefCount(o);
                     return NULL;
                 }
+                if (consumer->seen_time < 0) {
+                    rdbReportCorruptRDB("Stream consumer with a negative seen time");
+                    decrRefCount(o);
+                    return NULL;
+                }
 
                 if (rdbtype >= RDB_TYPE_STREAM_LISTPACKS_3) {
                     consumer->active_time = rdbLoadMillisecondTime(rdb,RDB_VERSION);
@@ -4412,6 +4424,12 @@ robj *rdbLoadObject(int rdbtype, rio *rdb, sds key, int dbid, int rdbver, int *e
                         decrRefCount(o);
                         return NULL;
                     }
+                    /* -1 means the consumer was never active. */
+                    if (consumer->active_time < -1) {
+                        rdbReportCorruptRDB("Stream consumer with an invalid active time");
+                        decrRefCount(o);
+                        return NULL;
+                    }
                 } else {
                     /* That's the best estimate we got */
                     consumer->active_time = consumer->seen_time;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`anetIsFifo`
- 外部函数：`check`
- 外部函数：`decrRefCount`
- 外部函数：`dictGetIterator`
- 外部函数：`dictGetUnsignedIntegerVal`
- 外部函数：`dictNext`
- 外部函数：`dictRelease`
- 外部函数：`dictReleaseIterator`
- 外部函数：`exit`
- 外部函数：`hashTemplateDecrHoldRef`
- 外部函数：`hashTemplateGetById`
- 外部函数：`isRestoreContext`
- 外部函数：`memrev64ifbe`
- 外部函数：`proceed`
- 外部函数：`raxTryInsert`
- 外部函数：`rdbCheckError`
- 外部函数：`rdbReportError`
- 外部函数：`read`
- 外部函数：`redis_check_rdb_main`
- 外部函数：`rioRead`
- 外部函数：`serverLog`
- 外部函数：`snprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vsnprintf`
- 大写宏：`CLIENT_ID_AOF`
- 大写宏：`FIFO`
- 大写宏：`INT64_MAX`
- 大写宏：`LL_VERBOSE`
- 大写宏：`LL_WARNING`
- 大写宏：`NULL`
- 大写宏：`PEL`
- 大写宏：`RDB`
- 大写宏：`RDB_TYPE_STREAM_LISTPACKS_3`
- 大写宏：`RDB_VERSION`
- 大写宏：`RESTORE`
- 大写宏：`VERBOSE`
- 外部类型：`Cannot`
- 外部类型：`Check`
- 外部类型：`Clear`
- 外部类型：`Convert`
- 外部类型：`Duplicated`
- 外部类型：`Failure`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Internal`
- 外部类型：`Terminating`
- 外部类型：`That`
- 外部类型：`int64_t`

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

1. 完成上面检查清单后评论 `/case accept auto-redis-bdfa670da4` → 本草稿移入 `cases/defect/auto-redis-bdfa670da4/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
