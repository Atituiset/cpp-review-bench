# auto-sqlite-767ba5dbd6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b48e54e42bfc38e8d2f3597e177519560e6caf9c](https://github.com/sqlite/sqlite/commit/b48e54e42bfc38e8d2f3597e177519560e6caf9c) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-31 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b48e54e42bfc38e8d2f3597e177519560e6caf9c (https://github.com/sqlite/sqlite/commit/b48e54e42bfc38e8d2f3597e177519560e6caf9c)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b48e54e42bfc38e8d2f3597e177519560e6caf9c js/wasm: add a __multi3() impl to the libc stub because -O3 needs it via sqlite3_str_vprintf() (via sqlite3Multiply128() :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -296,6 +296,36 @@ int getentropy(void *p, size_t n){
   return wasm_entropy(p, n);
 }
 
+/*
+** Return the low 128 bits of a*b.  Clang generates calls to this
+** function, which normally lives in its compiler-rt library, for
+** 128-bit multiplication.  It does so even for code which does not use
+** 128-bit types if the optimizer recognizes that code as the long form
+** of such a multiplication, as in sqlite3Multiply128().
+**
+** The body of this function is also such a long form, so it must not be
+** optimized.  Otherwise the compiler may replace it with a call to
+** itself.
+*/
+__attribute__((optnone))
+__int128 __multi3(__int128 a, __int128 b){
+  typedef unsigned long long u64;
+  u64 aLo = (u64)a;
+  u64 bLo = (u64)b;
+  u64 a0 = aLo & 0xffffffff;
+  u64 a1 = aLo >> 32;
+  u64 b0 = bLo & 0xffffffff;
+  u64 b1 = bLo >> 32;
+  u64 a0b0 = a0 * b0;
+  u64 a0b1 = a0 * b1;
+  u64 a1b0 = a1 * b0;
+  u64 t = (a0b0 >> 32) + (a0b1 & 0xffffffff) + (a1b0 & 0xffffffff);
+  u64 lo = (a0b0 & 0xffffffff) | (t << 32);
+  u64 hi = a1*b1 + (a0b1 >> 32) + (a1b0 >> 32) + (t >> 32);
+  hi += aLo*(u64)(b >> 64) + (u64)(a >> 64)*bLo;
+  return (__int128)(((unsigned __int128)hi << 64) | lo);
+}
+
 /* There is nothing to clean up, so abort() just traps. */
 void abort(void){
   __builtin_trap();
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__builtin_trap`
- 外部函数：`wasm_entropy`
- 外部类型：`There`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-767ba5dbd6` → 本草稿移入 `cases/defect/auto-sqlite-767ba5dbd6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
