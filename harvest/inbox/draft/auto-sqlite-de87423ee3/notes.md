# auto-sqlite-de87423ee3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#5e030c441d3597354f053180532a46970a401b77](https://github.com/sqlite/sqlite/commit/5e030c441d3597354f053180532a46970a401b77) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 8 |
| 编译错误数（gcc syntax-only） | 12（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #5e030c441d3597354f053180532a46970a401b77 (https://github.com/sqlite/sqlite/commit/5e030c441d3597354f053180532a46970a401b77)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 9（原始 PR diff 行 3808；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 5e030c441d3597354f053180532a46970a401b77 Fix a buffer overread that could follow an OOM in the session module. Report [bugs:/info/2026-12-05T12:54:05Z | 2026-12- :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1465,6 +1465,22 @@ static int sessionBufferGrow(SessionBuffer *p, i64 nByte, int *pRc){
   return (*pRc!=SQLITE_OK);
 }
 
+/*
+** Ensure that there is room in the buffer to append nByte bytes of data.
+** If not, use sqlite3_realloc() to grow the buffer so that there is.
+**
+** If successful, return zero. Otherwise, if an OOM condition is encountered,
+** set *pRc to SQLITE_NOMEM and return non-zero. If an OOM condition is
+** encountered, also free the buffer and zero the SessionBuffer structure.
+*/
+static int sessionBufferGrowOrFree(SessionBuffer *p, i64 nByte, int *pRc){
+  if( sessionBufferGrow(p, nByte, pRc) ){
+    sqlite3_free(p->aBuf);
+    memset(p, 0, sizeof(SessionBuffer));
+    return 1;
+  }
+  return 0;
+}
 
 /*
 ** This function is a no-op if *pRc is other than SQLITE_OK when it is 
@@ -3805,7 +3821,7 @@ static int sessionChangesetReadTblhdr(sqlite3_changeset_iter *p){
       p->in.iNext += nVarint;
       nByte = p->nCol * sizeof(sqlite3_value*) * 2 + nCopy;
       p->tblhdr.nBuf = 0;
-      sessionBufferGrow(&p->tblhdr, nByte, &rc);
+      sessionBufferGrowOrFree(&p->tblhdr, nByte, &rc);
     }else{
       rc = SQLITE_CORRUPT_BKPT;
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 外部类型：`Allocations`
- 外部类型：`It`
- 外部类型：`SessionBuffer`
- 外部类型：`The`
- 外部类型：`This`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-de87423ee3` → 本草稿移入 `cases/defect/auto-sqlite-de87423ee3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
