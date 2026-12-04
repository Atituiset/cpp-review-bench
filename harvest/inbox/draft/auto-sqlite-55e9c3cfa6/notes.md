# auto-sqlite-55e9c3cfa6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#d95803c19c86b05661c747bf07a7d07adc0c6297](https://github.com/sqlite/sqlite/commit/d95803c19c86b05661c747bf07a7d07adc0c6297) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-04 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 14（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #d95803c19c86b05661c747bf07a7d07adc0c6297 (https://github.com/sqlite/sqlite/commit/d95803c19c86b05661c747bf07a7d07adc0c6297)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT d95803c19c86b05661c747bf07a7d07adc0c6297 Check SQLITE_LIMIT_LENGTH before allocating memory in concat(), concat_ws(), :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -255,6 +255,9 @@ static void mallocWithAlarm(int n, void **pp){
   ** or else a crash results.  Hence, do not attempt to optimize out the
   ** following xRoundup() call. */
   nFull = sqlite3GlobalConfig.m.xRoundup(n);
+  /* An xRoundup() result smaller than n, other than 0, is a bug in the
+  ** custom allocator.  A result of 0 causes the allocation to fail. */
+  assert( nFull>=n || nFull==0 );
 
   sqlite3StatusHighwater(SQLITE_STATUS_MALLOC_SIZE, n);
   if( mem0.alarmThreshold>0 ){
@@ -281,6 +284,7 @@ static void mallocWithAlarm(int n, void **pp){
     p = sqlite3GlobalConfig.m.xMalloc(nFull);
   }
 #endif
+  assert( p==0 || nFull>0 );  /* xMalloc(0) must return NULL */
   if( p ){
     nFull = sqlite3MallocSize(p);
     sqlite3StatusUp(SQLITE_STATUS_MEMORY_USED, nFull);
@@ -520,6 +524,8 @@ void *sqlite3Realloc(void *pOld, u64 nBytes){
   ** argument to xRealloc is always a value returned by a prior call to
   ** xRoundup. */
   nNew = sqlite3GlobalConfig.m.xRoundup((int)nBytes);
+  /* A result of 0 from xRoundup() causes the allocation to fail. */
+  assert( nNew>=(int)nBytes || nNew==0 );
   if( nOld==nNew ){
     pNew = pOld;
   }else if( sqlite3GlobalConfig.bMemstat ){
@@ -543,13 +549,15 @@ void *sqlite3Realloc(void *pOld, u64 nBytes){
       pNew = sqlite3GlobalConfig.m.xRealloc(pOld, nNew);
     }
 #endif
+    assert( pNew==0 || nNew>0 );  /* xRealloc(p,0) must return NULL */
     if( pNew ){
       nNew = sqlite3MallocSize(pNew);
       sqlite3StatusUp(SQLITE_STATUS_MEMORY_USED, nNew-nOld);
     }
     sqlite3_mutex_leave(mem0.mutex);
   }else{
     pNew = sqlite3GlobalConfig.m.xRealloc(pOld, nNew);
+    assert( pNew==0 || nNew>0 );  /* xRealloc(p,0) must return NULL */
   }
   assert( EIGHT_BYTE_ALIGNMENT(pNew) ); /* IMP: R-11148-40995 */
   return pNew;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3MemdebugHasType`
- 外部函数：`sqlite3StatusHighwater`
- 外部函数：`sqlite3StatusUp`
- 外部函数：`sqlite3_mutex_leave`
- 外部函数：`sqlite3_soft_heap_limit`
- 外部函数：`xMalloc`
- 外部函数：`xRealloc`
- 外部函数：`xRoundup`
- 外部函数：`xSize`
- 大写宏：`EIGHT_BYTE_ALIGNMENT`
- 大写宏：`GLOBAL`
- 大写宏：`IMP`
- 大写宏：`MEMTYPE_HEAP`
- 大写宏：`SQLITE_STATUS_MALLOC_SIZE`
- 大写宏：`SQLITE_STATUS_MEMORY_USED`
- 大写宏：`SQLITE_WSD`
- 外部类型：`Hence`
- 外部类型：`Mem0Global`
- 外部类型：`Mutex`
- 外部类型：`The`
- 外部类型：`True`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-55e9c3cfa6` → 本草稿移入 `cases/defect/auto-sqlite-55e9c3cfa6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
