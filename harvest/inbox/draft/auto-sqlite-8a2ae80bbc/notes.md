# auto-sqlite-8a2ae80bbc

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54](https://github.com/sqlite/sqlite/commit/b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 0 |
| 编译错误数（gcc syntax-only） | 3（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54 (https://github.com/sqlite/sqlite/commit/b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b891cbb0cc9f5f955aaeeb9c44b96b2fab27ff54 In vec1, improve checks that prevent corrupt models from being loaded. Report [bugs:/info/2026-12-05T12:48:15Z | 2026-12 :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -5359,6 +5359,14 @@ static int vec1DecodeModel(
     }
   }else if( nCodebook>0 ){
     pMod->nCodeElem = (pMod->hdr.nElem + nCodebook-1)/nCodebook;
+
+    /* Each codebook must cover at least one element of the vector. A
+    ** model produced by training always has nCodebook set to the minimum
+    ** number of nCodeElem sized sub-vectors required to cover the vector. */
+    if( (u32)(nCodebook-1)*pMod->nCodeElem>=pMod->hdr.nElem ){
+      *pzErr = sqlite3_mprintf("vec1: model is corrupt");
+      return SQLITE_ERROR;
+    }
     pMod->aModel = (float*)pCsr;
     pCsr += (nCodebook*pMod->nCodeElem*VEC1_PQ_CODEBOOK_SZ * sizeof_f32);
   }
```

## 移植要点

外部符号依赖（启发式未列出，移植者补）：

- 外部函数：（待填）
- 外部类型/宏：（待填）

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-8a2ae80bbc` → 本草稿移入 `cases/defect/auto-sqlite-8a2ae80bbc/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
