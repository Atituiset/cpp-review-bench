# auto-sqlite-274ec13a10

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#9c488afe6367398d55235aa8cc542c7fada4f2d0](https://github.com/sqlite/sqlite/commit/9c488afe6367398d55235aa8cc542c7fada4f2d0) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 20（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9c488afe6367398d55235aa8cc542c7fada4f2d0 (https://github.com/sqlite/sqlite/commit/9c488afe6367398d55235aa8cc542c7fada4f2d0)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 1464；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9c488afe6367398d55235aa8cc542c7fada4f2d0 Improved rounding accuracy for floating-point to text conversions with 16 or :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1461,7 +1461,22 @@ void sqlite3FpDecode(FpDecode *p, double r, int iRound, int mxRound){
     v = (v<<11) | U64_BIT(63);
     e -= 1086;
   }
-  sqlite3Fp2Convert10(v, e, (iRound<=0||iRound>=16)?18:iRound+3, &v, &exp);  
+  /* Request a few more digits than will be kept, for accurate rounding.
+  ** sqlite3Fp2Convert10() truncates when asked for fewer than 18 digits
+  ** but rounds when asked for 18.  Ask for 18 only when more than 16
+  ** digits might be kept, which requires the "!" flag.  Otherwise the
+  ** value would be rounded twice. */
+  n = iRound>mxRound ? mxRound : iRound;
+  if( n<=0 ){
+    n = mxRound>16 ? 18 : 17;
+  }else if( n>16 ){
+    n = 18;
+  }else if( n>=14 ){
+    n = 17;
+  }else{
+    n += 3;
+  }
+  sqlite3Fp2Convert10(v, e, n, &v, &exp);
 
   /* Extract significant digits, start at the right-most slot in p->zBuf
   ** and working back to the right.  "i" keeps track of the next slot in
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__umulh`
- 外部函数：`assert`
- 外部函数：`defined`
- 大写宏：`SQLITE_DISABLE_INTRINSIC`
- 大写宏：`UINT64_C`
- 外部类型：`Extract`
- 外部类型：`__uint128_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-274ec13a10` → 本草稿移入 `cases/defect/auto-sqlite-274ec13a10/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
