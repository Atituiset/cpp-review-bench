# auto-redis-7f2f90eda7

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16543](https://github.com/redis/redis/pull/16543) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 62 |
| 编译错误数（gcc syntax-only） | 25（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16543 (https://github.com/redis/redis/pull/16543)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16543 Fix crash in RM_ListInsert on a missing key or a key of another type :: PR 修复动作推断：修复前缺判空即解引用（短路保护 if(ptr && ptr->...)）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5254,6 +5254,10 @@ int RM_ListInsert(RedisModuleKey *key, long index, RedisModuleString *value) {
         /* Insert before the first element => push head. */
         return RM_ListPush(key, REDISMODULE_LIST_HEAD, value);
     }
+    if (!key->kv || key->kv->type != OBJ_LIST) {
+        errno = ENOTSUP;
+        return REDISMODULE_ERR;
+    }
     if (server.memory_tracking_enabled)
         oldsize = kvobjAllocSize(key->kv);
     listTypeTryConversionAppend(key->kv, &value, 0, 0, moduleFreeListIterator, key);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`createHashObject`
- 外部函数：`createListListpackObject`
- 外部函数：`createStreamObject`
- 外部函数：`createZsetListpackObject`
- 外部函数：`dbAdd`
- 外部函数：`flag`
- 外部函数：`getKeySlot`
- 外部函数：`kvobjAllocSize`
- 外部函数：`listTypeLength`
- 外部函数：`listTypePush`
- 外部函数：`listTypeResetIterator`
- 外部函数：`listTypeTryConversionAppend`
- 外部函数：`serverAssert`
- 外部函数：`signalKeyAsReady`
- 外部函数：`signalKeyAsReadyNonEmptyList`
- 外部函数：`streamIteratorStop`
- 外部函数：`streamKeyLoaded`
- 外部函数：`too`
- 外部函数：`updateKeysizesHist`
- 外部函数：`updateSlotAllocSize`
- 外部函数：`zfree`
- 大写宏：`BLMOVEM`
- 大写宏：`EBADF`
- 大写宏：`EINVAL`
- 大写宏：`ENOTSUP`
- 大写宏：`EXACTLY`
- 大写宏：`LIST_HEAD`
- 大写宏：`LIST_TAIL`
- 大写宏：`NULL`
- 大写宏：`OBJ_LIST`
- 大写宏：`OBJ_STREAM`
- 大写宏：`OBJ_ZSET`
- 大写宏：`REDISMODULE_ERR`
- 大写宏：`REDISMODULE_KEYTYPE_HASH`
- 大写宏：`REDISMODULE_KEYTYPE_LIST`
- 大写宏：`REDISMODULE_KEYTYPE_STREAM`
- 大写宏：`REDISMODULE_KEYTYPE_ZSET`
- 大写宏：`REDISMODULE_LIST_HEAD`
- 大写宏：`REDISMODULE_OK`
- 大写宏：`REDISMODULE_WRITE`
- 大写宏：`REDISMODULE_ZSET_RANGE_`
- 外部类型：`Current`
- 外部类型：`End`
- 外部类型：`Fields`
- 外部类型：`Flag`
- 外部类型：`Insert`
- 外部类型：`Iterator`
- 外部类型：`Key`
- 外部类型：`Lex`
- 外部类型：`List`
- 外部类型：`No`
- 外部类型：`Node`
- 外部类型：`Opening`
- 外部类型：`RedisModuleCtx`
- 外部类型：`RedisModuleKey`
- 外部类型：`RedisModuleString`
- 外部类型：`Score`
- 外部类型：`Start`
- 外部类型：`Stream`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Value`
- 外部类型：`Zset`
- 外部类型：`int64_t`
- 外部类型：`size_t`
- 外部类型：`uint32_t`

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

1. 完成上面检查清单后评论 `/case accept auto-redis-7f2f90eda7` → 本草稿移入 `cases/defect/auto-redis-7f2f90eda7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
