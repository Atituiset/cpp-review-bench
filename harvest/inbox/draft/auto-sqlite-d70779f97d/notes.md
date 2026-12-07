# auto-sqlite-d70779f97d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#9651e49bf81bdfb1b82a835327fd0c7af5a8346e](https://github.com/sqlite/sqlite/commit/9651e49bf81bdfb1b82a835327fd0c7af5a8346e) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-07 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 55 |
| 编译错误数（gcc syntax-only） | 17（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #9651e49bf81bdfb1b82a835327fd0c7af5a8346e (https://github.com/sqlite/sqlite/commit/9651e49bf81bdfb1b82a835327fd0c7af5a8346e)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 9651e49bf81bdfb1b82a835327fd0c7af5a8346e Fix harmless compilation warnings on builds without mmap(). Add the --rbu flag to the configure script to simplify testi :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -412,7 +412,9 @@ static int posixOpen(const char *zFile, int flags, int mode){
 
 /* Forward reference */
 static int openDirectory(const char*, int*);
+#if !defined(SQLITE_OMIT_WAL) || SQLITE_MAX_MMAP_SIZE>0
 static int unixGetpagesize(void);
+#endif
 
 /*
 ** Many system calls are accessed through pointer-to-functions so that
@@ -5731,6 +5733,10 @@ static int unixFetch(sqlite3_file *fd, i64 iOff, int nAmt, void **pp){
       pFd->nFetchOut++;
     }
   }
+#else
+  UNUSED_PARAMETER(fd);
+  UNUSED_PARAMETER(iOff);
+  UNUSED_PARAMETER(nAmt);
 #endif
   return SQLITE_OK;
 }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`build`
- 外部函数：`defined`
- 外部函数：`getpagesize`
- 外部函数：`int`
- 外部函数：`memset`
- 外部函数：`osClose`
- 外部函数：`osFcntl`
- 外部函数：`osFstat`
- 外部函数：`osUnlink`
- 外部函数：`robust_open`
- 外部函数：`s`
- 外部函数：`sqlite3_log`
- 外部函数：`sqlite3_snprintf`
- 外部函数：`strerror`
- 外部函数：`strerror_r`
- 外部函数：`strlen`
- 外部函数：`sysconf`
- 外部函数：`unixLogErrorAtLine`
- 大写宏：`ANDROID`
- 大写宏：`EINTR`
- 大写宏：`FD_CLOEXEC`
- 大写宏：`F_GETFD`
- 大写宏：`F_SETFD`
- 大写宏：`GNU`
- 大写宏：`HAVE_STRERROR_R`
- 大写宏：`OPENDIR`
- 大写宏：`OSTRACE`
- 大写宏：`OS_VXWORKS`
- 大写宏：`O_CLOEXEC`
- 大写宏：`O_CREAT`
- 大写宏：`O_EXCL`
- 大写宏：`O_RDONLY`
- 大写宏：`POSIX`
- 大写宏：`SDK`
- 大写宏：`SQLITE_CANTOPEN_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_THREADSAFE`
- 大写宏：`SQLITE_WARNING`
- 大写宏：`STRERROR_R_CHAR_P`
- 外部类型：`Android`
- 外部类型：`File`
- 外部类型：`Forum`
- 外部类型：`Forward`
- 外部类型：`If`
- 外部类型：`Incorrectly`
- 外部类型：`Many`
- 外部类型：`Message`
- 外部类型：`Name`
- 外部类型：`Non`
- 外部类型：`Not`
- 外部类型：`Otherwise`
- 外部类型：`SQLite`
- 外部类型：`Saved`
- 外部类型：`Source`
- 外部类型：`That`
- 外部类型：`This`
- 外部类型：`mode_t`
- 外部类型：`stat`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-d70779f97d` → 本草稿移入 `cases/defect/auto-sqlite-d70779f97d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
