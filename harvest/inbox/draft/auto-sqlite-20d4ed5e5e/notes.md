# auto-sqlite-20d4ed5e5e

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#ff8c3ccacbe823f4534430619ff28f614cab5e92](https://github.com/sqlite/sqlite/commit/ff8c3ccacbe823f4534430619ff28f614cab5e92) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-08 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 6 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #ff8c3ccacbe823f4534430619ff28f614cab5e92 (https://github.com/sqlite/sqlite/commit/ff8c3ccacbe823f4534430619ff28f614cab5e92)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 522；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT ff8c3ccacbe823f4534430619ff28f614cab5e92 Small size reduction and performance improvement in the SQL tokenizer. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -515,14 +515,15 @@ int main(int argc, char **argv){
   qsort(aKeywordTable, nKeyword, sizeof(aKeywordTable[0]), keywordCompare3);
 
   /* Figure out how big to make the hash table in order to minimize the
-  ** number of collisions */
-  bestSize = nKeyword;
+  ** number of collisions.  Only consider powers of two, so that the
+  ** generated code can use a mask instead of a division. */
+  bestSize = 1;
   bestCount = nKeyword*nKeyword;
-  for(i=nKeyword/2; i<=2*nKeyword; i++){
-    if( i<=0 ) continue;
+  for(i=1; i<=2*nKeyword; i*=2){
+    if( i<nKeyword/2 ) continue;
     for(j=0; j<i; j++) aKWHash[j] = 0;
     for(j=0; j<nKeyword; j++){
-      h = aKeywordTable[j].hash % i;
+      h = aKeywordTable[j].hash & (i-1);
       aKWHash[h] *= 2;
       aKWHash[h]++;
     }
@@ -536,7 +537,7 @@ int main(int argc, char **argv){
   /* Compute the hash */
   for(i=0; i<bestSize; i++) aKWHash[i] = 0;
   for(i=0; i<nKeyword; i++){
-    h = aKeywordTable[i].hash % bestSize;
+    h = aKeywordTable[i].hash & (bestSize-1);
     aKeywordTable[i].iNext = aKWHash[h];
     aKWHash[h] = i+1;
     reorder(&aKWHash[h]);
@@ -674,15 +675,19 @@ int main(int argc, char **argv){
   printf("  assert( n>=2 );\n");
   printf("  i = ((charMap(z[0])*%d) %c", HASH_C0, HASH_CC);
   printf(" (charMap(z[n-1])*%d) %c", HASH_C1, HASH_CC);
-  printf(" n*%d) %% %d;\n", HASH_C2, bestSize);
+  printf(" n*%d) & %d;\n", HASH_C2, bestSize-1);
   printf("  for(i=(int)aKWHash[i]; i>0; i=aKWNext[i]){\n");
   printf("    if( aKWLen[i]!=n ) continue;\n");
   printf("    zKW = &zKWText[aKWOffset[i]];\n");
   printf("#ifdef SQLITE_ASCII\n");
   printf("    if( (z[0]&~0x20)!=zKW[0] ) continue;\n");
   printf("    if( (z[1]&~0x20)!=zKW[1] ) continue;\n");
   printf("    j = 2;\n");
-  printf("    while( j<n && (z[j]&~0x20)==zKW[j] ){ j++; }\n");
+  printf("    if( j<n ){\n");
+  printf("      do{\n");
+  printf("        if( (z[j]&~0x20)!=zKW[j] ) break;\n");
+  printf("      }while( ++j<n );\n");
+  printf("    }\n");
   printf("#endif\n");
   printf("#ifdef SQLITE_EBCDIC\n");
   printf("    if( toupper(z[0])!=zKW[0] ) continue;\n");
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`charMap`
- 外部函数：`qsort`
- 外部函数：`toupper`
- 大写宏：`SQLITE_ASCII`
- 大写宏：`SQLITE_EBCDIC`
- 外部类型：`Compute`
- 外部类型：`Figure`
- 外部类型：`Keyword`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-20d4ed5e5e` → 本草稿移入 `cases/defect/auto-sqlite-20d4ed5e5e/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
