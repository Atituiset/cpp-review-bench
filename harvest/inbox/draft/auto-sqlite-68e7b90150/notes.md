# auto-sqlite-68e7b90150

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f287777d6beb8a3c694769277d4cb0857ef6070e](https://github.com/sqlite/sqlite/commit/f287777d6beb8a3c694769277d4cb0857ef6070e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 29 |
| 编译错误数（gcc syntax-only） | 62（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f287777d6beb8a3c694769277d4cb0857ef6070e (https://github.com/sqlite/sqlite/commit/f287777d6beb8a3c694769277d4cb0857ef6070e)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 9294；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f287777d6beb8a3c694769277d4cb0857ef6070e Minor code tweaks to help static analyzers recognize the the Bloom filter :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -9284,17 +9284,19 @@ case OP_FilterAdd: {
   pIn1 = &aMem[pOp->p1];
   assert( pIn1->flags & MEM_Blob );
   assert( pIn1->n>0 );
+  assert( pIn1->n<=10000000 );  /* Bloom filters never exceed 10MB */
   h = filterHash(aMem, pOp);
 #ifdef SQLITE_DEBUG
   if( db->flags&SQLITE_VdbeTrace ){
     int ii;
     for(ii=pOp->p3; ii<pOp->p3+pOp->p4.i; ii++){
       registerTrace(ii, &aMem[ii]);
     }
-    printf("hash: %llu modulo %d -> %u\n", h, pIn1->n, (int)(h%pIn1->n));
+    printf("hash: %llu modulo %llu -> %llu\n", h, ((u64)pIn1->n)*8,
+           h%(((u64)pIn1->n)*8));
   }
 #endif
-  h %= (pIn1->n*8);
+  h %= ((u64)pIn1->n)*8;
   pIn1->z[h/8] |= 1<<(h&7);
   break;
 }
@@ -9320,17 +9322,19 @@ case OP_Filter: {          /* jump */
   pIn1 = &aMem[pOp->p1];
   assert( (pIn1->flags & MEM_Blob)!=0 );
   assert( pIn1->n >= 1 );
+  assert( pIn1->n<=10000000 );  /* Bloom filters never exceed 10MB */
   h = filterHash(aMem, pOp);
 #ifdef SQLITE_DEBUG
   if( db->flags&SQLITE_VdbeTrace ){
     int ii;
     for(ii=pOp->p3; ii<pOp->p3+pOp->p4.i; ii++){
       registerTrace(ii, &aMem[ii]);
     }
-    printf("hash: %llu modulo %d -> %u\n", h, pIn1->n, (int)(h%pIn1->n));
+    printf("hash: %llu modulo %llu -> %llu\n", h, ((u64)pIn1->n)*8,
+           h%(((u64)pIn1->n)*8));
   }
 #endif
-  h %= (pIn1->n*8);
+  h %= ((u64)pIn1->n)*8;
   if( (pIn1->z[h/8] & (1<<(h&7)))==0 ){
     VdbeBranchTaken(1, 2);
     p->aCounter[SQLITE_STMTSTATUS_FILTER_HIT]++;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memcpy`
- 外部函数：`printf`
- 外部函数：`sqlite3StrAccumFinish`
- 外部函数：`sqlite3StrAccumInit`
- 外部函数：`sqlite3VdbeCheckMemInvariants`
- 外部函数：`sqlite3VdbeIntValue`
- 外部函数：`sqlite3VdbeMemIsRowSet`
- 外部函数：`sqlite3_str_appendchar`
- 外部函数：`sqlite3_str_appendf`
- 大写宏：`MIN`
- 大写宏：`NULL`
- 大写宏：`P4_INT32`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`SQLITE_OMIT_FLOATING_POINT`
- 大写宏：`SQLITE_STMTSTATUS_FILTER_HIT`
- 外部类型：`MEM_Blob`
- 外部类型：`MEM_Dyn`
- 外部类型：`MEM_Ephem`
- 外部类型：`MEM_Int`
- 外部类型：`MEM_IntReal`
- 外部类型：`MEM_Null`
- 外部类型：`MEM_Real`
- 外部类型：`MEM_Static`
- 外部类型：`MEM_Str`
- 外部类型：`MEM_Subtype`
- 外部类型：`MEM_Term`
- 外部类型：`MEM_Undefined`
- 外部类型：`MEM_Zero`
- 外部类型：`Mem`
- 外部类型：`Op`
- 外部类型：`SQLITE_VdbeTrace`
- 外部类型：`StrAccum`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-68e7b90150` → 本草稿移入 `cases/defect/auto-sqlite-68e7b90150/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
