# auto-sqlite-19228bf699

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#01d2ef3cb63efd8212382f23b810bee0e80eab7c](https://github.com/sqlite/sqlite/commit/01d2ef3cb63efd8212382f23b810bee0e80eab7c) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-10 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 30（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #01d2ef3cb63efd8212382f23b810bee0e80eab7c (https://github.com/sqlite/sqlite/commit/01d2ef3cb63efd8212382f23b810bee0e80eab7c)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 8483；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 01d2ef3cb63efd8212382f23b810bee0e80eab7c Unroll a hot loop in balance_nonroot() for a reasonable performance boost :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -8250,6 +8250,37 @@ static void copyNodeContent(MemPage *pFrom, MemPage *pTo, int *pRC){
   }
 }
 
+/*
+** Store in apCell[] pointers to the N cells whose 2-byte offsets are in
+** the cell pointer array that starts at piCell, on the page aData[].
+** Return a pointer to the first cell pointer not used.
+**
+** This is a hot spot in balance_nonroot(), so do four cells at a time.
+*/
+static u8 *balanceLoadCells(
+  u8 **apCell,          /* Write cell pointers here */
+  u8 *piCell,           /* First entry of the cell pointer array to read */
+  int N,                /* Number of cells */
+  u8 *aData,            /* The page */
+  u16 maskPage          /* Mask applied to each cell offset */
+){
+  while( N>=4 ){
+    apCell[0] = aData + (maskPage & get2byteAligned(piCell));
+    apCell[1] = aData + (maskPage & get2byteAligned(piCell+2));
+    apCell[2] = aData + (maskPage & get2byteAligned(piCell+4));
+    apCell[3] = aData + (maskPage & get2byteAligned(piCell+6));
+    apCell += 4;
+    piCell += 8;
+    N -= 4;
+  }
+  while( N>0 ){
+    *(apCell++) = aData + (maskPage & get2byteAligned(piCell));
+    piCell += 2;
+    N--;
+  }
+  return piCell;
+}
+
 /*
 ** This routine redistributes cells on the iParentIdx'th child of pParent
 ** (hereafter "the page") and up to 2 siblings so that all pages have about the
@@ -8480,7 +8511,6 @@ static int balance_nonroot(
     u16 maskPage = pOld->maskPage;
     u8 *piCell = aData + pOld->cellOffset;
     u8 *piEnd;
-    u8 **ppCell;
     VVA_ONLY( int nCellAtStart = b.nCell; )
 
     /* Verify that all sibling pages are of the same "type" (table-leaf,
@@ -8515,10 +8545,9 @@ static int balance_nonroot(
         goto balance_cleanup;
       }
       limit = pOld->aiOvfl[0];
-      for(j=0; j<limit; j++){
-        b.apCell[b.nCell+j] = aData + (maskPage & get2byteAligned(piCell));
-        piCell += 2;
-      }
+      assert( b.nCell+limit<=nMaxCells );
+      piCell = balanceLoadCells(&b.apCell[b.nCell], piCell, limit,
+                                aData, maskPage);
       b.nCell += limit;
       for(k=0; k<pOld->nOverflow; k++){
         assert( k==0 || pOld->aiOvfl[k-1]+1==pOld->aiOvfl[k] );/* NOTE 1 */
@@ -8528,13 +8557,10 @@ static int balance_nonroot(
     }
     piEnd = aData + pOld->cellOffset + 2*pOld->nCell;
     /* Collect cell pointers before updating the cell count. */
-    ppCell = &b.apCell[b.nCell];
-    while( piCell<piEnd ){
-      assert( ppCell<&b.apCell[nMaxCells] );
-      *ppCell++ = aData + (maskPage & get2byteAligned(piCell));
-      piCell += 2;
-    }
-    b.nCell = (int)(ppCell - b.apCell);
+    j = (int)(piEnd - piCell)/2;
+    assert( b.nCell+j<=nMaxCells );
+    balanceLoadCells(&b.apCell[b.nCell], piCell, j, aData, maskPage);
+    b.nCell += j;
     assert( (b.nCell-nCellAtStart)==(pOld->nCell+pOld->nOverflow) );
 
     cntOld[i] = b.nCell;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`get2byteAligned`
- 大写宏：`NOTE`
- 大写宏：`VVA_ONLY`
- 外部类型：`Collect`
- 外部类型：`This`
- 外部类型：`Verify`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-19228bf699` → 本草稿移入 `cases/defect/auto-sqlite-19228bf699/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
