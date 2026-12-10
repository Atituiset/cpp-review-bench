# auto-sqlite-6a7c01fce3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8e6c3d1bda825476b7c0df634d81d85b8811eee2](https://github.com/sqlite/sqlite/commit/8e6c3d1bda825476b7c0df634d81d85b8811eee2) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 6（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8e6c3d1bda825476b7c0df634d81d85b8811eee2 (https://github.com/sqlite/sqlite/commit/8e6c3d1bda825476b7c0df634d81d85b8811eee2)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 5116；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8e6c3d1bda825476b7c0df634d81d85b8811eee2 Size reduction and performance enhancement for vdbeRecordCompareString(). :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5110,14 +5110,18 @@ static int vdbeRecordCompareString(
   assert( pPKey2->aMem[0].z == pPKey2->u.z );
   vdbeAssertFieldCountWithinLimits(nKey1, pKey1, pPKey2->pKeyInfo);
   serial_type = (signed char)(aKey1[1]);
+  if( serial_type<0 ){
+    /* Decode a two-byte serial type here.  Pass anything larger to the
+    ** general routine.  Not taking the address of serial_type keeps this
+    ** routine cheap to call. */
+    if( aKey1[2]>=0x80 ){
+      return sqlite3VdbeRecordCompareWithSkip(nKey1, pKey1, pPKey2, 0);
+    }
+    serial_type = ((aKey1[1]&0x7f)<<7) | aKey1[2];
+    assert( serial_type>=12 || CORRUPT_DB );
+  }
 
-vrcs_restart:
   if( serial_type<12 ){
-    if( serial_type<0 ){
-      sqlite3GetVarint32(&aKey1[1], (u32*)&serial_type);
-      if( serial_type>=12 ) goto vrcs_restart;
-      assert( CORRUPT_DB );
-    }
     res = pPKey2->r1;      /* (pKey1/nKey1) is a number or a null */
   }else if( !(serial_type & 0x01) ){
     res = pPKey2->r2;      /* (pKey1/nKey1) is a blob */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3GetVarint32`
- 外部函数：`vdbeAssertFieldCountWithinLimits`
- 大写宏：`CORRUPT_DB`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-6a7c01fce3` → 本草稿移入 `cases/defect/auto-sqlite-6a7c01fce3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
