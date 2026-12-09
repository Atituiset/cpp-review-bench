# auto-sqlite-3aa9b41eec

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0df8a197ec5f3dc2a84b00309a18e11ac1baa89e](https://github.com/sqlite/sqlite/commit/0df8a197ec5f3dc2a84b00309a18e11ac1baa89e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 45 |
| 编译错误数（gcc syntax-only） | 10（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0df8a197ec5f3dc2a84b00309a18e11ac1baa89e (https://github.com/sqlite/sqlite/commit/0df8a197ec5f3dc2a84b00309a18e11ac1baa89e)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 4878；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0df8a197ec5f3dc2a84b00309a18e11ac1baa89e Add a few UNUSED_PARAMETER() entries for msys builds. Squelch a signed-vs-unsigned comparison warning. :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3930,6 +3930,11 @@ static int winFetch(sqlite3_file *fd, i64 iOff, int nAmt, void **pp){
       pFd->nFetchOut++;
     }
   }
+#else
+  UNUSED_PARAMETER(fd);
+  UNUSED_PARAMETER(iOff);
+  UNUSED_PARAMETER(nAmt);
+  UNUSED_PARAMETER(pp);
 #endif
 
   OSTRACE(("FETCH pid=%lu, pFile=%p, pp=%p, *pp=%p, rc=SQLITE_OK\n",
@@ -3973,6 +3978,10 @@ static int winUnfetch(sqlite3_file *fd, i64 iOff, void *p){
   }
 
   assert( pFd->nFetchOut>=0 );
+#else
+  UNUSED_PARAMETER(fd);
+  UNUSED_PARAMETER(iOff);
+  UNUSED_PARAMETER(p);
 #endif
 
   OSTRACE(("UNFETCH pid=%lu, pFile=%p, rc=SQLITE_OK\n",
@@ -4875,7 +4884,7 @@ static int winFullPathnameNoMutex(
 
             if( rc==SQLITE_OK ){
               nByte = cygReadlink(zIn, zDel, nFull-1);
-              if( nByte ==(DWORD)-1 ){
+              if( nByte==(int)(DWORD)-1 ){
                 rc = winLogError(SQLITE_CANTOPEN_BKPT, (DWORD)cygErrno,
                                  "readlink", zIn);
               }else{
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`cygErrno`
- 外部函数：`cygReadlink`
- 外部函数：`int`
- 外部函数：`lx`
- 外部函数：`osLocalFree`
- 外部函数：`osWideCharToMultiByte`
- 外部函数：`ptrdiff_t`
- 外部函数：`s`
- 外部函数：`sqlite3BeginBenignMalloc`
- 外部函数：`sqlite3EndBenignMalloc`
- 外部函数：`sqlite3MallocZero`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_log`
- 外部函数：`sqlite3_snprintf`
- 外部函数：`winLogErrorAtLine`
- 外部函数：`winUnicodeToUtf8`
- 大写宏：`CP_UTF8`
- 大写宏：`DWORD`
- 大写宏：`FETCH`
- 大写宏：`FORMAT_MESSAGE_ALLOCATE_BUFFER`
- 大写宏：`FORMAT_MESSAGE_FROM_SYSTEM`
- 大写宏：`FORMAT_MESSAGE_IGNORE_INSERTS`
- 大写宏：`HLOCAL`
- 大写宏：`LPBOOL`
- 大写宏：`LPCSTR`
- 大写宏：`LPCVOID`
- 大写宏：`LPCWSTR`
- 大写宏：`LPSTR`
- 大写宏：`LPWSTR`
- 大写宏：`NULL`
- 大写宏：`OSTRACE`
- 大写宏：`SQLITE_CANTOPEN_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`UINT`
- 大写宏：`UNFETCH`
- 大写宏：`UTF8`
- 大写宏：`WINAPI`
- 外部类型：`File`
- 外部类型：`FormatMessage`
- 外部类型：`Human`
- 外部类型：`Loop`
- 外部类型：`Name`
- 外部类型：`OsError`
- 外部类型：`Otherwise`
- 外部类型：`SQLite`
- 外部类型：`Source`
- 外部类型：`TCHARs`
- 外部类型：`Win32`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3aa9b41eec` → 本草稿移入 `cases/defect/auto-sqlite-3aa9b41eec/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
