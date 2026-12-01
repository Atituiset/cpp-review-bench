# auto-sqlite-108db03c96

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b7120573730f77217f77acebf220f22a21736474](https://github.com/sqlite/sqlite/commit/b7120573730f77217f77acebf220f22a21736474) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-01 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 54 |
| 编译错误数（gcc syntax-only） | 46（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b7120573730f77217f77acebf220f22a21736474 (https://github.com/sqlite/sqlite/commit/b7120573730f77217f77acebf220f22a21736474)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 4080；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b7120573730f77217f77acebf220f22a21736474 When writing to WAL, write page data before the frame header in most cases. :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -4077,10 +4077,23 @@ static int walWriteOneFrame(
   u8 aFrame[WAL_FRAME_HDRSIZE];   /* Buffer to assemble frame-header in */
   pData = pPage->pData;
   walEncodeFrame(p->pWal, pPage->pgno, nTruncate, pData, aFrame);
-  rc = walWriteToLog(p, aFrame, sizeof(aFrame), iOffset);
-  if( rc ) return rc;
-  /* Write the page data */
-  rc = walWriteToLog(p, pData, p->szPage, iOffset+sizeof(aFrame));
+  if( iOffset<p->iSyncPoint
+   && iOffset+WAL_FRAME_HDRSIZE+p->szPage>=p->iSyncPoint
+  ){
+    /* This padding frame reaches the sync point.  Write it in order, so
+    ** that nothing ahead of the sync point is written after the sync. */
+    rc = walWriteToLog(p, aFrame, sizeof(aFrame), iOffset);
+    if( rc ) return rc;
+    rc = walWriteToLog(p, pData, p->szPage, iOffset+sizeof(aFrame));
+  }else{
+    /* Write the page data before the frame header, so that we do not rely
+    ** on the checksum to detect stale pages on a process exit.  (The cksum
+    ** still comes into play on a power-loss/system-crash but the probability
+    ** of cksum failure is vanishingly small so that is an acceptable risk.) */
+    rc = walWriteToLog(p, pData, p->szPage, iOffset+sizeof(aFrame));
+    if( rc ) return rc;
+    rc = walWriteToLog(p, aFrame, sizeof(aFrame), iOffset);
+  }
   return rc;
 }
 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`callback`
- 外部函数：`memcpy`
- 外部函数：`memset`
- 外部函数：`size`
- 外部函数：`sqlite3OsSync`
- 外部函数：`sqlite3OsWrite`
- 外部函数：`sqlite3Put4byte`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_get_snapshot`
- 大写宏：`NULL`
- 大写宏：`OUT`
- 大写宏：`SEH_TRY`
- 大写宏：`SHM`
- 大写宏：`SQLITE_BIGENDIAN`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`SQLITE_ENABLE_SETLK_TIMEOUT`
- 大写宏：`SQLITE_ENABLE_SNAPSHOT`
- 大写宏：`SQLITE_USE_SEH`
- 大写宏：`VFS`
- 大写宏：`WAL`
- 大写宏：`WAL_RDONLY`
- 大写宏：`WAL_RDWR`
- 大写宏：`WAL_SHM_RDONLY`
- 大写宏：`WAL_SYNC_FLAGS`
- 外部类型：`Buffer`
- 外部类型：`Bytes`
- 外部类型：`Checkpoint`
- 外部类型：`Content`
- 外部类型：`Database`
- 外部类型：`File`
- 外部类型：`Final`
- 外部类型：`Flags`
- 外部类型：`Fsync`
- 外部类型：`Ignore`
- 外部类型：`Initial`
- 外部类型：`Mask`
- 外部类型：`Must`
- 外部类型：`Name`
- 外部类型：`New`
- 外部类型：`Non`
- 外部类型：`Number`
- 外部类型：`On`
- 外部类型：`Pad`
- 外部类型：`Pointer`
- 外部类型：`Size`
- 外部类型：`Start`
- 外部类型：`System`
- 外部类型：`The`
- 外部类型：`Transaction`
- 外部类型：`True`
- 外部类型：`Truncate`
- 外部类型：`Value`
- 外部类型：`Wal`
- 外部类型：`WalIndexHdr`
- 外部类型：`WalWriter`
- 外部类型：`Which`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-108db03c96` → 本草稿移入 `cases/defect/auto-sqlite-108db03c96/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
