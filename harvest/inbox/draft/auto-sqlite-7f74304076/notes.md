# auto-sqlite-7f74304076

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#1827d154ea49f5fe9dc920d668466047b7ed7b66](https://github.com/sqlite/sqlite/commit/1827d154ea49f5fe9dc920d668466047b7ed7b66) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-09 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 94 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #1827d154ea49f5fe9dc920d668466047b7ed7b66 (https://github.com/sqlite/sqlite/commit/1827d154ea49f5fe9dc920d668466047b7ed7b66)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 4072；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 1827d154ea49f5fe9dc920d668466047b7ed7b66 Various Cygwin fixes and cleanups from Jan Nijtmans: (1) fix build for gcc < 11. (2) header and ptrdiff_t portability tw :: PR 修复动作推断：修复前缺判空即解引用（加 null 检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -651,42 +651,42 @@ static struct win_syscall {
 #else
   { "getenv",                   (SYSCALL)0,                      0 },
 #endif
-#define osGetenv ((const char *(*)(const char *))aSyscall[53].pCurrent)
+#define cygGetenv ((const char *(*)(const char *))aSyscall[53].pCurrent)
 
 #ifndef _WIN32
   { "getcwd",                   (SYSCALL)getcwd,                 0 },
 #else
   { "getcwd",                   (SYSCALL)0,                      0 },
 #endif
-#define osGetcwd ((char*(*)(char*,size_t))aSyscall[54].pCurrent)
+#define cygGetcwd ((char*(*)(char*,size_t))aSyscall[54].pCurrent)
 
 #ifndef _WIN32
   { "readlink",                 (SYSCALL)readlink,               0 },
 #else
   { "readlink",                 (SYSCALL)0,                      0 },
 #endif
-#define osReadlink ((ssize_t(*)(const char*,char*,size_t))aSyscall[55].pCurrent)
+#define cygReadlink ((ptrdiff_t(*)(const char*,char*,size_t))aSyscall[55].pCurrent)
 
 #ifndef _WIN32
   { "lstat",                    (SYSCALL)lstat,                  0 },
 #else
   { "lstat",                    (SYSCALL)0,                      0 },
 #endif
-#define osLstat ((int(*)(const char*,struct stat*))aSyscall[56].pCurrent)
+#define cygLstat ((int(*)(const char*,struct stat*))aSyscall[56].pCurrent)
 
 #ifndef _WIN32
   { "__errno",                  (SYSCALL)__errno,                0 },
 #else
   { "__errno",                  (SYSCALL)0,                      0 },
 #endif
-#define osErrno (*((int*(*)(void))aSyscall[57].pCurrent)())
+#define cygErrno (*((int*(*)(void))aSyscall[57].pCurrent)())
 
 #ifndef _WIN32
   { "cygwin_conv_path",         (SYSCALL)cygwin_conv_path,       0 },
 #else
   { "cygwin_conv_path",         (SYSCALL)0,                      0 },
 #endif
-#define osCygwin_conv_path ((size_t(*)(unsigned int, \
+#define cygConvPath ((size_t(*)(unsigned int, \
     const void *, void *, size_t))aSyscall[58].pCurrent)
 
   { "GetDriveTypeW",            (SYSCALL)GetDriveTypeW,          0 },
@@ -2860,12 +2860,12 @@ static LPWSTR winConvertFromUtf8Filename(const char *zFilename){
 #ifdef __CYGWIN__
   int nChar;
 
-  if( osCygwin_conv_path && !(winIsDriveLetterAndColon(zFilename)
+  if( cygConvPath && !(winIsDriveLetterAndColon(zFilename)
       && winIsDirSep(zFilename[2])) ){
     i64 nByte;
     int convertflag = CCP_POSIX_TO_WIN_W;
     if( !strchr(zFilename, '/') ) convertflag |= CCP_RELATIVE;
-    nByte = (i64)osCygwin_conv_path(convertflag,
+    nByte = (i64)cygConvPath(convertflag,
         zFilename, 0, 0);
     if( nByte>0 ){
       zConverted = sqlite3MallocZero(12+(u64)nByte);
@@ -2874,7 +2874,7 @@ static LPWSTR winConvertFromUtf8Filename(const char *zFilename){
       }
       /* Filenames should be prefixed, except when converted
        * full path already starts with "\\?\". */
-      if( osCygwin_conv_path(convertflag, zFilename,
+      if( cygConvPath(convertflag, zFilename,
                            zConverted+4, nByte)==0 ){
         if( (convertflag&CCP_RELATIVE) ){
           memmove(zConverted, zConverted+4, nByte);
@@ -4069,7 +4069,7 @@ static int winMakeEndInDirSep(int nBuf, char *zBuf){
       if( winIsDirSep(zBuf[nLen-1]) ){
         return 1;
       }else if( nLen+1<nBuf ){
-        if( !osGetenv ){
+        if( !cygGetenv ){
           zBuf[nLen] = winGetDirSep();
         }else if( winIsDriveLetterAndColon(zBuf) && winIsDirSep(zBuf[2]) ){
           zBuf[nLen] = '\\';
@@ -4154,7 +4154,7 @@ static int winGetTempname(sqlite3_vfs *pVfs, char **pzBuf){
   }
 
 #if defined(__CYGWIN__)
-  else if( osGetenv!=NULL ){
+  else if( cygGetenv!=NULL ){
     static const char *azDirs[] = {
        0, /* getenv("SQLITE_TMPDIR") */
        0, /* getenv("TMPDIR") */
@@ -4170,11 +4170,11 @@ static int winGetTempname(sqlite3_vfs *pVfs, char **pzBuf){
     unsigned int i;
     const char *zDir = 0;
 
-    if( !azDirs[0] ) azDirs[0] = osGetenv("SQLITE_TMPDIR");
-    if( !azDirs[1] ) azDirs[1] = osGetenv("TMPDIR");
-    if( !azDirs[2] ) azDirs[2] = osGetenv("TMP");
-    if( !
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`getenv`
- 外部函数：`int`
- 外部函数：`lstat`
- 外部函数：`lx`
- 外部函数：`memcmp`
- 外部函数：`memcpy`
- 外部函数：`memmove`
- 外部函数：`memset`
- 外部函数：`osErrno`
- 外部函数：`osFormatMessageW`
- 外部函数：`osGetFileAttributesExW`
- 外部函数：`osGetLastError`
- 外部函数：`osGetcwd`
- 外部函数：`osGetenv`
- 外部函数：`osLocalFree`
- 外部函数：`osLstat`
- 外部函数：`osMultiByteToWideChar`
- 外部函数：`osReadlink`
- 外部函数：`osSleep`
- 外部函数：`osWideCharToMultiByte`
- 外部函数：`s`
- 外部函数：`size_t`
- 外部函数：`sqlite3BeginBenignMalloc`
- 外部函数：`sqlite3EndBenignMalloc`
- 外部函数：`sqlite3Isalpha`
- 外部函数：`sqlite3MallocZero`
- 外部函数：`sqlite3Strlen30`
- 外部函数：`sqlite3_free`
- 外部函数：`sqlite3_log`
- 外部函数：`sqlite3_snprintf`
- 外部函数：`ssize_t`
- 外部函数：`strchr`
- 外部函数：`winGetDirSep`
- 外部函数：`winIoerrCanRetry2`
- 外部函数：`winIsDirSep`
- 外部函数：`winLogErrorAtLine`
- 外部函数：`winRetryIoerr`
- 大写宏：`API`
- 大写宏：`BOOL`
- 大写宏：`CCP_POSIX_TO_WIN_W`
- 大写宏：`CCP_RELATIVE`
- 大写宏：`CP_UTF8`
- 大写宏：`DWORD`
- 大写宏：`ENOENT`
- 大写宏：`ERROR_ACCESS_DENIED`
- 大写宏：`ERROR_DEV_NOT_EXIST`
- 大写宏：`ERROR_LOCK_VIOLATION`
- 大写宏：`ERROR_NETNAME_DELETED`
- 大写宏：`ERROR_NETWORK_UNREACHABLE`
- 大写宏：`ERROR_SEM_TIMEOUT`
- 大写宏：`ERROR_SHARING_VIOLATION`
- 大写宏：`FILENAME`
- 大写宏：`FILE_ATTRIBUTE_DIRECTORY`
- 大写宏：`FORMAT_MESSAGE_ALLOCATE_BUFFER`
- 大写宏：`FORMAT_MESSAGE_FROM_SYSTEM`
- 大写宏：`FORMAT_MESSAGE_IGNORE_INSERTS`
- 大写宏：`GET_FILEEX_INFO_LEVELS`
- 大写宏：`HLOCAL`
- 大写宏：`LPBOOL`
- 大写宏：`LPCSTR`
- 大写宏：`LPCVOID`
- 大写宏：`LPCWSTR`
- 大写宏：`LPSTR`
- 大写宏：`LPVOID`
- 大写宏：`LPWSTR`
- 大写宏：`NULL`
- 大写宏：`OSTRACE`
- 大写宏：`SQLITE_CANTOPEN_BKPT`
- 大写宏：`SQLITE_ERROR`
- 大写宏：`SQLITE_IOERR_NOMEM`
- 大写宏：`SQLITE_IOERR_NOMEM_BKPT`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_TMPDIR`
- 大写宏：`TEMP`
- 大写宏：`TMP`
- 大写宏：`TMPDIR`
- 大写宏：`UINT`
- 大写宏：`UNC`
- 大写宏：`USERPROFILE`
- 大写宏：`UTF8`
- 大写宏：`VOID`
- 大写宏：`WCHAR`
- 大写宏：`WIN32_FILE_ATTRIBUTE_DATA`
- 大写宏：`WINAPI`
- 外部类型：`Call`
- 外部类型：`Cygwin`
- 外部类型：`File`
- 外部类型：`Filenames`
- 外部类型：`FormatMessage`
- 外部类型：`GetDriveTypeW`
- 外部类型：`GetFileExInfoStandard`
- 外部类型：`Human`
- 外部类型：`Invalid`
- 外部类型：`Loop`
- 外部类型：`Name`
- 外部类型：`On`
- 外部类型：`OsError`
- 外部类型：`Otherwise`
- 外部类型：`SQLite`
- 外部类型：`Set`
- 外部类型：`Source`
- 外部类型：`TCHARs`
- 外部类型：`Win32`
- 外部类型：`size_t`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-7f74304076` → 本草稿移入 `cases/defect/auto-sqlite-7f74304076/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
