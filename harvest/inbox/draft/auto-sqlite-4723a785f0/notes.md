# auto-sqlite-4723a785f0

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#f88870b9f8778e74d53be3a00e850de8c2c256d6](https://github.com/sqlite/sqlite/commit/f88870b9f8778e74d53be3a00e850de8c2c256d6) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 63 |
| 编译错误数（gcc syntax-only） | 26（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f88870b9f8778e74d53be3a00e850de8c2c256d6 (https://github.com/sqlite/sqlite/commit/f88870b9f8778e74d53be3a00e850de8c2c256d6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 437；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f88870b9f8778e74d53be3a00e850de8c2c256d6 JS/WASM: now builds without Emscripten by default, using any compatible clang (including the one provided by Emscripten' :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -213,27 +213,27 @@
 #include <assert.h>
 
 /*
-** SQLITE_WASM_EXPORT is functionally identical to EMSCRIPTEN_KEEPALIVE
-** but is not Emscripten-specific. It explicitly marks functions for
-** export into the target wasm file without requiring explicit listing
-** of those functions in Emscripten's -sEXPORTED_FUNCTIONS=... list
-** (or equivalent in other build platforms). Any function with neither
-** this attribute nor which is listed as an explicit export will not
-** be exported from the wasm file (but may still be used internally
-** within the wasm file).
+** SQLITE_WASM_EXPORT2(RETTYPE,NAME,SIG) declares function NAME and
+** marks it for export from the wasm file under that same name,
+** without requiring explicit listing of the function in Emscripten's
+** -sEXPORTED_FUNCTIONS=... list (or equivalent in other build
+** platforms). Any function with neither this attribute nor which is
+** listed as an explicit export will not be exported from the wasm file
+** (but may still be used internally within the wasm file).
 **
 ** The functions in this file (sqlite3-wasm.c) which require exporting
-** are marked with this flag. They may also be added to any explicit
+** are declared with this macro. They may also be added to any explicit
 ** build-time export list but need not be. All of these APIs are
 ** intended for use only within the project's own JS/WASM code, and
 ** not by client code, so an argument can be made for reducing their
 ** visibility by not including them in any build-time export lists.
 **
-** 2025-12-01: for use in non-Emscripten builds, we need a more
-** invasive macro which explicitly names the export:
-** SQLITE_WASM_EXPORT2.
+** The export_name attribute is what makes this work with both
+** Emscripten and a plain clang/wasm-ld build. A function marked only
+** with visibility("default") (Emscripten's EMSCRIPTEN_KEEPALIVE) is
+** exported by Emscripten but not by wasm-ld, absent wasm-ld's
+** --export-dynamic flag.
 */
-#define SQLITE_WASM_EXPORT __attribute__((used,visibility("default")))
 #define SQLITE_WASM_EXPORT_NAMED(X) __attribute__((export_name(#X),used,visibility("default")))
 #define SQLITE_WASM_EXPORT2(RETTYPE,NAME,SIG) SQLITE_WASM_EXPORT_NAMED(NAME) RETTYPE NAME SIG
 
@@ -302,7 +302,7 @@ SQLITE_WASM_EXPORT2(sqlite3__wasm_disposal_notifier_f *,
 **
 ** The caveat here is that custom variants need to account for
 ** exporting any necessary symbols (e.g. sqlite3_activate_see()).  We
-** cannot export them from here using SQLITE_WASM_EXPORT because that
+** cannot export them from here using SQLITE_WASM_EXPORT2 because that
 ** attribute (apparently) has to be part of the function definition.
 ** The canonical build process specifically supports SEE, exporting
 ** its additional functions when building against an SEE copy of
@@ -322,6 +322,12 @@ SQLITE_WASM_EXPORT2(sqlite3__wasm_disposal_notifier_f *,
 #  error "This wasm build requires sqlite3.c internals added in 3.55.0"
 #endif
 
+/*
+** In builds without os_unix.c, the "memfs" VFS is the default VFS
+** and provides sqlite3_os_init().
+*/
+#include "sqlite3-vfs-memfs.c"
+
 /*
 ** State for the "pseudo-stack" allocator implemented in
 ** sqlite3__wasm_pstack_xyz(). In order to avoid colliding with
@@ -334,31 +340,35 @@ SQLITE_WASM_EXPORT2(sqlite3__wasm_disposal_notifier_f *,
 ** storage for output pointers. We cannot reasonably size it large
 ** enough for general-purpose string conversions because some of our
 ** tests use input files (strings) of 16MB+.
+**
+** PStack_mem is declared as an array of 64-bit integers, rather than
+** bytes, so that the JS API can rely on the pstack being 8-byte
+** aligned.
 */
-static unsigned char PStack_mem[
-  1024 * 4 /* API docs guaranty at least 2kb and it's been set at 4kb
-              since it was introduced. */
+static sqlite3_uint64 PStack_mem[
+  1024 * 4 / 8 /* API docs guaranty at least 2kb and it's been set at 4kb
+                  since it was introduced. */
 ] = {0};
 static struct 
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__attribute__`
- 外部函数：`assert`
- 外部函数：`attribute`
- 外部函数：`create_file`
- 外部函数：`export_name`
- 外部函数：`file`
- 外部函数：`files`
- 外部函数：`fprintf`
- 外部函数：`int`
- 外部函数：`outf`
- 外部函数：`snprintf`
- 外部函数：`sqlite3__wasm_db_export_chunked`
- 外部函数：`sqlite3__wasm_db_serialize`
- 外部函数：`sqlite3__wasm_enum_json`
- 外部函数：`sqlite3__wasm_pstack_restore`
- 外部函数：`sqlite3__wasm_pstack_xyz`
- 外部函数：`sqlite3_activate_see`
- 外部函数：`sqlite3_file_control`
- 外部函数：`symbols`
- 外部函数：`visibility`
- 外部函数：`xCallback`
- 外部函数：`xFileSize`
- 外部函数：`xLock`
- 外部函数：`xRead`
- 外部函数：`xTruncate`
- 外部函数：`xUnlock`
- 大写宏：`API`
- 大写宏：`C99`
- 大写宏：`EMSCRIPTEN_KEEPALIVE`
- 大写宏：`EOF`
- 大写宏：`JSON`
- 大写宏：`LEVEL`
- 大写宏：`NAME`
- 大写宏：`NOT`
- 大写宏：`RETTYPE`
- 大写宏：`SEE`
- 大写宏：`SIG`
- 大写宏：`SQLITE_FCNTL_FILE_POINTER`
- 大写宏：`SQLITE_IOERR_SHORT_READ`
- 大写宏：`SQLITE_LOCK_EXCLUSIVE`
- 大写宏：`SQLITE_NOTFOUND`
- 大写宏：`TXT`
- 大写宏：`VFS`
- 大写宏：`WASM`
- 外部类型：`APIs`
- 外部类型：`All`
- 外部类型：`Any`
- 外部类型：`Current`
- 外部类型：`Emscripten`
- 外部类型：`If`
- 外部类型：`In`
- 外部类型：`It`
- 外部类型：`One`
- 外部类型：`PStack`
- 外部类型：`PStack_mem`
- 外部类型：`Reduce`
- 外部类型：`Results`
- 外部类型：`Returns`
- 外部类型：`Sets`
- 外部类型：`State`
- 外部类型：`The`
- 外部类型：`They`
- 外部类型：`This`
- 外部类型：`Unlike`
- 外部类型：`We`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-4723a785f0` → 本草稿移入 `cases/defect/auto-sqlite-4723a785f0/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
