# auto-sqlite-d7b544c6c6

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#12afef887dc33befd4cde66b7ba21c8c0c2f092a](https://github.com/sqlite/sqlite/commit/12afef887dc33befd4cde66b7ba21c8c0c2f092a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-30 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 43 |
| 编译错误数（gcc syntax-only） | 108（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #12afef887dc33befd4cde66b7ba21c8c0c2f092a (https://github.com/sqlite/sqlite/commit/12afef887dc33befd4cde66b7ba21c8c0c2f092a)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 9619；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 12afef887dc33befd4cde66b7ba21c8c0c2f092a In vec1, update the undocumented stats returned via the "distance" column for non-NN queries. This also fixed the proble :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -9587,42 +9587,27 @@ static int vec1GetVector(
 static int vec1QuantizeReconstructionError2(
   Vec1Model *pMod,                /* Model to use for quantization */
   const float *aIn,               /* Input vector */
-  char **pzEnc,
   double *prError                 /* OUT: Round trip error */
 ){
   const int nElem = (int)pMod->hdr.nElem;
   float *aRound = 0;
   u8 *aCode = 0;
   int nCode = vec1EncodedVectorSize(pMod);
-  char *zEnc = 0;
-  int iEnc = 0;
-  int ii;
 
-  zEnc = (char*)vec1MallocZero(
-      nElem * 8 +
+  aRound = (float*)vec1MallocZero(
       nElem * sizeof_f32 +             /* aRound[] */
       nCode                            /* aCode[] */
   );
-  if( zEnc==0 ){
+  if( aRound==0 ){
     return SQLITE_NOMEM;
   }
-  aRound = (float*)&zEnc[nElem * 8];
   aCode = (u8*)&aRound[nElem];
 
   vec1EncodeVector(pMod, aIn, aCode);
   vec1DecodeVector(pMod, aCode, aRound);
 
   *prError = vec1L2Dist(aIn, aRound, nElem);
-  zEnc[iEnc++] = '[';
-  for(ii=0; ii<nCode; ii++){
-    if( ii!=0 ) zEnc[iEnc++] = ',';
-    if( aCode[ii]>=100 ) zEnc[iEnc++] = (aCode[ii] / 100) + '0';
-    if( aCode[ii]>=10 ) zEnc[iEnc++] = ((aCode[ii] / 10) % 10) + '0';
-    zEnc[iEnc++] = (aCode[ii] % 10) + '0';
-  }
-  zEnc[iEnc++] = ']';
-
-  *pzEnc = zEnc;
+  sqlite3_free(aRound);
   return SQLITE_OK;
 }
 
@@ -9645,13 +9630,10 @@ static void vec1DistanceStats(sqlite3_context *ctx, Vec1Csr *pCsr){
         int iBucket = 0;
         double fCoarseError = 0.0;
         double fReconError = 0.0;
-        double fNorm = 0.0;
         const float *aTransform = 0;
-        char *zEnc = 0;
   
         if( pMod->hdr.nBucket>1 || pMod->hdr.nCodebook>0 ){
           aTransform = vec1TransformInputVector(pMod, pTab->aTmpVec, aVec); 
-          fNorm = vec1VectorNorm2(aTransform, nElem);
         }
 
         /* Find bucket and coarse error if applicable. */
@@ -9672,18 +9654,14 @@ static void vec1DistanceStats(sqlite3_context *ctx, Vec1Csr *pCsr){
         /* Find reconstruction error if applicable. */
         if( pMod->hdr.nCodebook>0 ){
           rc = vec1QuantizeReconstructionError2(
-              pMod, aTransform, &zEnc, &fReconError
+              pMod, aTransform, &fReconError
           );
         }
 
         pCsr->zDistance = vec1MPrintf(&rc, 
-            "{bucket:%d, coarse_error:%f, reconstruction_error:%f, code: %s}",
-            iBucket, 
-            fNorm==0.0 ? 0.0 : sqrt(fCoarseError/fNorm), 
-            fNorm==0.0 ? 0.0 : sqrt(fReconError/fNorm),
-            zEnc ? zEnc : "null"
-            );
-        sqlite3_free(zEnc);
+            "{bucket:%d, coarse_error:%f, reconstruction_error:%f}",
+            iBucket, fCoarseError, fReconError
+        );
       }
     }
     sqlite3_free(pFree);
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`_mm256_castps256_ps128`
- 外部函数：`_mm256_extractf128_ps`
- 外部函数：`_mm256_fmadd_ps`
- 外部函数：`_mm256_loadu_ps`
- 外部函数：`_mm256_set1_ps`
- 外部函数：`_mm256_setzero_ps`
- 外部函数：`_mm256_storeu_ps`
- 外部函数：`_mm256_sub_ps`
- 外部函数：`_mm_add_ps`
- 外部函数：`_mm_cvtss_f32`
- 外部函数：`_mm_hadd_ps`
- 外部函数：`assert`
- 外部函数：`defined`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`sqlite3_vmprintf`
- 外部函数：`va_end`
- 外部函数：`va_start`
- 外部函数：`vaddvq_f32`
- 外部函数：`vdupq_n_f32`
- 外部函数：`vfmaq_f32`
- 外部函数：`vld1q_f32`
- 外部函数：`vmlaq_f32`
- 外部函数：`vst1q_f32`
- 外部函数：`vsubq_f32`
- 大写宏：`HUGE_VAL`
- 大写宏：`OUT`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`WHT`
- 外部类型：`But`
- 外部类型：`Create`
- 外部类型：`Encoded`
- 外部类型：`Find`
- 外部类型：`If`
- 外部类型：`Input`
- 外部类型：`Model`
- 外部类型：`Populate`
- 外部类型：`Process`
- 外部类型：`Round`
- 外部类型：`Sum`
- 外部类型：`The`
- 外部类型：`Then`
- 外部类型：`This`
- 外部类型：`Vec1Model`
- 外部类型：`float32x4_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d7b544c6c6` → 本草稿移入 `cases/defect/auto-sqlite-d7b544c6c6/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
