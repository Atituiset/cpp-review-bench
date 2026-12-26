# auto-redis-4ef90a0c93

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16561](https://github.com/redis/redis/pull/16561) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-26 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16561 (https://github.com/redis/redis/pull/16561)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 3841；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16561 Fix integer overflow and truncation in save config parameters :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3838,7 +3838,7 @@ static int setConfigSaveOption(standardConfig *config, sds *argv, int argc, cons
     }
     for (j = 0; j < argc; j++) {
         char *eptr;
-        long val;
+        long long val;
 
         val = strtoll(argv[j], &eptr, 10);
         if (eptr[0] != '\0' ||
@@ -3863,11 +3863,11 @@ static int setConfigSaveOption(standardConfig *config, sds *argv, int argc, cons
     }
 
     for (j = 0; j < argc; j += 2) {
-        time_t seconds;
-        int changes;
+        long long sec_val = strtoll(argv[j],NULL,10);
+        long long chg_val = strtoll(argv[j+1],NULL,10);
+        time_t seconds = sec_val > LONG_MAX ? (time_t)LONG_MAX : (time_t)sec_val;
+        int changes = chg_val > INT_MAX ? INT_MAX : (int)chg_val;
 
-        seconds = strtoll(argv[j],NULL,10);
-        changes = strtoll(argv[j+1],NULL,10);
         appendServerSaveParams(seconds, changes);
     }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`strtoll`
- 外部函数：`zrealloc`
- 大写宏：`NULL`
- 外部类型：`saveparam`
- 外部类型：`time_t`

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

1. 完成上面检查清单后评论 `/case accept auto-redis-4ef90a0c93` → 本草稿移入 `cases/defect/auto-redis-4ef90a0c93/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
