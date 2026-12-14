# auto-sqlite-e2f392653d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0fe0bc3d2534668aa2bc42ba197ca73362428700](https://github.com/sqlite/sqlite/commit/0fe0bc3d2534668aa2bc42ba197ca73362428700) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 10 |
| 编译错误数（gcc syntax-only） | 20（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0fe0bc3d2534668aa2bc42ba197ca73362428700 (https://github.com/sqlite/sqlite/commit/0fe0bc3d2534668aa2bc42ba197ca73362428700)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 3101；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0fe0bc3d2534668aa2bc42ba197ca73362428700 Add support for the SQLITE_MAX_RECURSION compile-time option the :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3010,6 +3010,7 @@ static const int aHardLimit[] = {
   SQLITE_MAX_SCHEMA,
   SQLITE_MAX_TRIGGER_STEPS,
   SQLITE_MAX_CTES,
+  SQLITE_MAX_RECURSION,
 };
 
 /*
@@ -3054,6 +3055,10 @@ static const int aHardLimit[] = {
 #if SQLITE_MAX_TRIGGER_STEPS<0 || SQLITE_MAX_TRIGGER_STEPS>65535
 # error SQLITE_MAX_TRIGGER_STEPS must be between 0 and 65535
 #endif
+#if SQLITE_MAX_RECURSION<0 \
+ || (SQLITE_MAX_RECURSION>0 && SQLITE_MAX_RECURSION<5)
+# error SQLITE_MAX_RECURSION must be either 0 or at least 5
+#endif
 
 
 /*
@@ -3098,7 +3103,8 @@ int sqlite3_limit(sqlite3 *db, int limitId, int newLimit){
   assert( aHardLimit[SQLITE_LIMIT_SCHEMA]==SQLITE_MAX_SCHEMA );
   assert( aHardLimit[SQLITE_LIMIT_TRIGGER_STEPS]==SQLITE_MAX_TRIGGER_STEPS );
   assert( aHardLimit[SQLITE_LIMIT_CTES]==SQLITE_MAX_CTES );
-  assert( SQLITE_LIMIT_CTES==(SQLITE_N_LIMIT-1) );
+  assert( aHardLimit[SQLITE_LIMIT_RECURSION]==SQLITE_MAX_RECURSION );
+  assert( SQLITE_LIMIT_RECURSION==(SQLITE_N_LIMIT-1) );
 
 
   if( limitId<0 || limitId>=SQLITE_N_LIMIT ){
@@ -3112,6 +3118,16 @@ int sqlite3_limit(sqlite3 *db, int limitId, int newLimit){
     }else if( newLimit<SQLITE_MIN_LENGTH && limitId==SQLITE_LIMIT_LENGTH ){
       newLimit = SQLITE_MIN_LENGTH;
     }
+#if SQLITE_MAX_RECURSION>0
+    if( limitId==SQLITE_LIMIT_RECURSION ){
+      /* Do not let the limit fall below the current recursion depth,
+      ** and keep the highwater mark no greater than the limit. */
+      if( newLimit<db->nVdbeExec+db->nPrepare ){
+        newLimit = db->nVdbeExec+db->nPrepare;
+      }
+      if( db->mxRecursion>newLimit ) db->mxRecursion = newLimit;
+    }
+#endif
     db->aLimit[limitId] = newLimit;
   }
   sqlite3_mutex_leave(db->mutex);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3_mutex_leave`
- 大写宏：`SQLITE_LIMIT_CTES`
- 大写宏：`SQLITE_LIMIT_LENGTH`
- 大写宏：`SQLITE_LIMIT_SCHEMA`
- 大写宏：`SQLITE_LIMIT_TRIGGER_STEPS`
- 大写宏：`SQLITE_MAX_CTES`
- 大写宏：`SQLITE_MAX_SCHEMA`
- 大写宏：`SQLITE_MAX_TRIGGER_STEPS`
- 大写宏：`SQLITE_MIN_LENGTH`
- 大写宏：`SQLITE_N_LIMIT`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-e2f392653d` → 本草稿移入 `cases/defect/auto-sqlite-e2f392653d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
