# auto-sqlite-8735be20a7

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0fe0bc3d2534668aa2bc42ba197ca73362428700](https://github.com/sqlite/sqlite/commit/0fe0bc3d2534668aa2bc42ba197ca73362428700) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-14 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 11 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0fe0bc3d2534668aa2bc42ba197ca73362428700 (https://github.com/sqlite/sqlite/commit/0fe0bc3d2534668aa2bc42ba197ca73362428700)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0fe0bc3d2534668aa2bc42ba197ca73362428700 Add support for the SQLITE_MAX_RECURSION compile-time option the :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -904,6 +904,22 @@ static int sqlite3LockAndPrepare(
     return SQLITE_MISUSE_BKPT;
   }
   sqlite3_mutex_enter(db->mutex);
+#if SQLITE_MAX_RECURSION>0
+  /* Refuse to prepare if doing so would exceed the recursion limit.
+  ** The limit is never less than mxRecursion, so the limit only needs
+  ** to be checked when the highwater mark is about to increase. */
+  assert( db->mxRecursion<=db->aLimit[SQLITE_LIMIT_RECURSION] );
+  db->nPrepare++;
+  if( db->nVdbeExec+db->nPrepare>db->mxRecursion ){
+    if( db->nVdbeExec+db->nPrepare>db->aLimit[SQLITE_LIMIT_RECURSION] ){
+      db->nPrepare--;
+      sqlite3ErrorWithMsg(db, SQLITE_ERROR, "recursion limit exceeded");
+      sqlite3_mutex_leave(db->mutex);
+      return SQLITE_ERROR;
+    }
+    db->mxRecursion = db->nVdbeExec+db->nPrepare;
+  }
+#endif
   sqlite3BtreeEnterAll(db);
   do{
     /* Make multiple attempts to compile the SQL, until it either succeeds
@@ -916,6 +932,9 @@ static int sqlite3LockAndPrepare(
   }while( (rc==SQLITE_ERROR_RETRY && ALWAYS(cnt<=SQLITE_MAX_PREPARE_RETRY))
        || (rc==SQLITE_SCHEMA && (sqlite3ResetOneSchema(db,-1,0), cnt)==1) );
   sqlite3BtreeLeaveAll(db);
+#if SQLITE_MAX_RECURSION>0
+  db->nPrepare--;
+#endif
   assert( rc!=SQLITE_ERROR_RETRY );
   rc = sqlite3ApiExit(db, rc);
   assert( (rc&db->errMask)==rc );
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3ApiExit`
- 外部函数：`sqlite3BtreeEnterAll`
- 外部函数：`sqlite3BtreeLeaveAll`
- 外部函数：`sqlite3ResetOneSchema`
- 外部函数：`sqlite3_mutex_enter`
- 大写宏：`ALWAYS`
- 大写宏：`SQL`
- 大写宏：`SQLITE_ERROR_RETRY`
- 大写宏：`SQLITE_MISUSE_BKPT`
- 大写宏：`SQLITE_SCHEMA`
- 外部类型：`Make`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-8735be20a7` → 本草稿移入 `cases/defect/auto-sqlite-8735be20a7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
