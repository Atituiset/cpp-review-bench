# auto-redis-6000e14b96

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16397](https://github.com/redis/redis/pull/16397) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-03 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 35 |
| 编译错误数（gcc syntax-only） | 29（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16397 (https://github.com/redis/redis/pull/16397)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 4200；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16397 Fix RDB load rejecting 0-live stream nodes written by older versions :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4197,7 +4197,7 @@ robj *rdbLoadObject(int rdbtype, rio *rdb, sds key, int dbid, int rdbver, int *e
             }
 
             long long lp_live;
-            if (!lpGetIntegerValue(first, &lp_live) || lp_live <= 0 ||
+            if (!lpGetIntegerValue(first, &lp_live) || lp_live < 0 ||
                 (uint64_t)lp_live > UINT64_MAX - live_entries)
             {
                 rdbReportCorruptRDB("Stream listpack bad entry count");
@@ -4206,6 +4206,15 @@ robj *rdbLoadObject(int rdbtype, rio *rdb, sds key, int dbid, int rdbver, int *e
                 zfree(lp);
                 return NULL;
             }
+
+            /* XTRIM MINID before Redis 8.12 (#15815) could leave a node
+             * whose entries are all deleted. Nothing in it is visible, so
+             * silently discard it and continue loading. */
+            if (lp_live == 0) {
+                sdsfree(nodekey);
+                zfree(lp);
+                continue;
+            }
             live_entries += lp_live;
 
             /* Insert the key in the radix tree. */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`anetIsFifo`
- 外部函数：`check`
- 外部函数：`dictGetIterator`
- 外部函数：`dictGetUnsignedIntegerVal`
- 外部函数：`dictNext`
- 外部函数：`dictRelease`
- 外部函数：`dictReleaseIterator`
- 外部函数：`exit`
- 外部函数：`hashTemplateDecrHoldRef`
- 外部函数：`hashTemplateGetById`
- 外部函数：`isRestoreContext`
- 外部函数：`lpGetIntegerValue`
- 外部函数：`proceed`
- 外部函数：`rdbCheckError`
- 外部函数：`rdbReportError`
- 外部函数：`read`
- 外部函数：`redis_check_rdb_main`
- 外部函数：`serverLog`
- 外部函数：`snprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vsnprintf`
- 外部函数：`zfree`
- 大写宏：`CLIENT_ID_AOF`
- 大写宏：`FIFO`
- 大写宏：`LL_VERBOSE`
- 大写宏：`LL_WARNING`
- 大写宏：`NULL`
- 大写宏：`RDB`
- 大写宏：`RESTORE`
- 大写宏：`UINT64_MAX`
- 大写宏：`VERBOSE`
- 外部类型：`Cannot`
- 外部类型：`Clear`
- 外部类型：`Failure`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`Insert`
- 外部类型：`Internal`
- 外部类型：`Stream`
- 外部类型：`Terminating`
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

1. 完成上面检查清单后评论 `/case accept auto-redis-6000e14b96` → 本草稿移入 `cases/defect/auto-redis-6000e14b96/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
