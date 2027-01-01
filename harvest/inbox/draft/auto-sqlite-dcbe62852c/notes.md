# auto-sqlite-dcbe62852c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#fa46979a14a43ca3dfd365c2e2b530a6d8bf4574](https://github.com/sqlite/sqlite/commit/fa46979a14a43ca3dfd365c2e2b530a6d8bf4574) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2027-01-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 21 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #fa46979a14a43ca3dfd365c2e2b530a6d8bf4574 (https://github.com/sqlite/sqlite/commit/fa46979a14a43ca3dfd365c2e2b530a6d8bf4574)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 2731；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT fa46979a14a43ca3dfd365c2e2b530a6d8bf4574 Fix the uniqueness recheck that runs after a REPLACE trigger fires, for  :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2699,7 +2699,11 @@ void sqlite3GenerateConstraintChecks(
     }
     if( regTrigCnt ){
       int addrBypass;  /* Jump destination to bypass recheck logic */
+      int addrCkEnd;   /* First opcode after the conflict check code */
+      int lblConflict; /* The copied check jumps here on a conflict */
 
+      addrCkEnd = addrConflictCk + nConflictCk;
+      lblConflict = sqlite3VdbeMakeLabel(pParse);
       sqlite3VdbeAddOp2(v, OP_AddImm, regTrigCnt, 1); /* incr trigger cnt */
       addrBypass = sqlite3VdbeAddOp0(v, OP_Goto);  /* Bypass recheck */
       VdbeComment((v, "bypass recheck"));
@@ -2717,7 +2721,8 @@ void sqlite3GenerateConstraintChecks(
       }
       /* Copy the constraint check code from above, except change
       ** the constraint-ok jump destination to be the address of
-      ** the next retest block */
+      ** the next retest block.  A jump to the end of the check code
+      ** means a conflict, so point it at the abort below. */
       while( nConflictCk>0 ){
         VdbeOp x;    /* Conflict check opcode to copy */
         /* The sqlite3VdbeAddOp4() call might reallocate the opcode array.
@@ -2728,19 +2733,22 @@ void sqlite3GenerateConstraintChecks(
           int p2;      /* New P2 value for copied conflict check opcode */
           const char *zP4;
           if( sqlite3OpcodeProperty[x.opcode]&OPFLG_JUMP ){
-            p2 = lblRecheckOk;
+            p2 = x.p2==addrCkEnd ? lblConflict : lblRecheckOk;
           }else{
             p2 = x.p2;
           }
           zP4 = x.p4type==P4_INT32 ? SQLITE_INT_TO_PTR(x.p4.i) : x.p4.z;
           sqlite3VdbeAddOp4(v, x.opcode, x.p1, p2, x.p3, zP4, x.p4type);
           sqlite3VdbeChangeP5(v, x.p5);
-          VdbeCoverageIf(v, p2!=x.p2);
+          VdbeCoverageIf(v, p2==x.p2);
+          VdbeCoverageIf(v, p2==lblConflict);
+          VdbeCoverageIf(v, p2==lblRecheckOk);
         }
         nConflictCk--;
         addrConflictCk++;
       }
       /* If the retest fails, issue an abort */
+      sqlite3VdbeResolveLabel(v, lblConflict);
       sqlite3UniqueConstraint(pParse, OE_Abort, pIdx);
 
       sqlite3VdbeJumpHere(v, addrBypass); /* Terminate the recheck bypass */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3UniqueConstraint`
- 外部函数：`sqlite3VdbeAddOp0`
- 外部函数：`sqlite3VdbeAddOp2`
- 外部函数：`sqlite3VdbeAddOp4`
- 外部函数：`sqlite3VdbeChangeP5`
- 外部函数：`sqlite3VdbeJumpHere`
- 大写宏：`OPFLG_JUMP`
- 大写宏：`P4_INT32`
- 大写宏：`SQLITE_INT_TO_PTR`
- 外部类型：`Bypass`
- 外部类型：`Conflict`
- 外部类型：`Copy`
- 外部类型：`If`
- 外部类型：`Jump`
- 外部类型：`New`
- 外部类型：`OE_Abort`
- 外部类型：`OP_AddImm`
- 外部类型：`OP_Goto`
- 外部类型：`Terminate`
- 外部类型：`The`
- 外部类型：`VdbeOp`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-dcbe62852c` → 本草稿移入 `cases/defect/auto-sqlite-dcbe62852c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
