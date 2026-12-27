# auto-sqlite-85cbd6d20b

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#36982701166fb4a5b0e11933967edc9d39a232cb](https://github.com/sqlite/sqlite/commit/36982701166fb4a5b0e11933967edc9d39a232cb) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-27 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 3 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #36982701166fb4a5b0e11933967edc9d39a232cb (https://github.com/sqlite/sqlite/commit/36982701166fb4a5b0e11933967edc9d39a232cb)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 767；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 36982701166fb4a5b0e11933967edc9d39a232cb CSV extension: fill missing columns with NULL, as documented, rather than with empty strings. An empty field following a :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -764,12 +764,20 @@ static int csvtabNext(sqlite3_vtab_cursor *cur){
     pCur->iRowid = -1;
   }else{
     pCur->iRowid++;
-    while( i<pTab->nCol ){
+    if( z==0 && i<pTab->nCol ){
+      /* The input ends with a ",", so the last field is an empty string. */
       sqlite3_free(pCur->azVal[i]);
       pCur->azVal[i] = sqlite3_mprintf("");
       pCur->aLen[i] = 0;
       i++;
     }
+    /* NULL-fill any missing columns. */
+    while( i<pTab->nCol ){
+      sqlite3_free(pCur->azVal[i]);
+      pCur->azVal[i] = 0;
+      pCur->aLen[i] = 0;
+      i++;
+    }
   }
   return SQLITE_OK;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_mprintf`
- 大写宏：`SQLITE_OK`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-85cbd6d20b` → 本草稿移入 `cases/defect/auto-sqlite-85cbd6d20b/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
