# auto-redis-9549d554fa

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16517](https://github.com/redis/redis/pull/16517) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-22 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16517 (https://github.com/redis/redis/pull/16517)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16517 Fix memory leak when redis.register_function gets a named argument twice :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -293,12 +293,17 @@ static int luaRegisterFunctionReadNamedArgs(lua_State *lua, registerFunctionArgs
             goto error;
         }
         const char *key = lua_tostring(lua, -2);
+        /* The keys are matched without regard to case, so the table can give
+         * the same argument more than once ('description' and 'Description').
+         * The value read last is used; release the one read before it. */
         if (!strcasecmp(key, "function_name")) {
+            if (name) sdsfree(name);
             if (!(name = luaGetStringSds(lua, -1))) {
                 err = "function_name argument given to redis.register_function must be a string";
                 goto error;
             }
         } else if (!strcasecmp(key, "description")) {
+            if (desc) sdsfree(desc);
             if (!(desc = luaGetStringSds(lua, -1))) {
                 err = "description argument given to redis.register_function must be a string";
                 goto error;
@@ -310,6 +315,10 @@ static int luaRegisterFunctionReadNamedArgs(lua_State *lua, registerFunctionArgs
             }
             int lua_function_ref = luaL_ref(lua, LUA_REGISTRYINDEX);
 
+            if (lua_f_ctx) {
+                lua_unref(lua, lua_f_ctx->lua_function_ref);
+                zfree(lua_f_ctx);
+            }
             lua_f_ctx = zmalloc(sizeof(*lua_f_ctx));
             lua_f_ctx->lua_function_ref = lua_function_ref;
             continue; /* value was already popped, so no need to pop it out. */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`luaGetStringSds`
- 外部函数：`luaL_ref`
- 外部函数：`lua_tostring`
- 外部函数：`strcasecmp`
- 外部函数：`zmalloc`
- 大写宏：`LUA_REGISTRYINDEX`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-redis-9549d554fa` → 本草稿移入 `cases/defect/auto-redis-9549d554fa/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
