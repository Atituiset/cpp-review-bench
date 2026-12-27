# auto-sqlite-9e008778b7

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e566a80857c38ae213f9fe7474bc5a5574d1627a](https://github.com/sqlite/sqlite/commit/e566a80857c38ae213f9fe7474bc5a5574d1627a) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-27 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 27 |
| 编译错误数（gcc syntax-only） | 13（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e566a80857c38ae213f9fe7474bc5a5574d1627a (https://github.com/sqlite/sqlite/commit/e566a80857c38ae213f9fe7474bc5a5574d1627a)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 4（原始 PR diff 行 326；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e566a80857c38ae213f9fe7474bc5a5574d1627a JS build: restore preprocessor version info in the amalgamated output. Remove the kludgy build-time stripping of unused- :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -13,11 +13,11 @@
 ************************************************************************
 **
 ** This is the auto-generated "amalgamation build" of libpitch's
-** libpitch.c. It was amalgamated using:
+** libpitch.c. It was amalgamated using libpitch:
 **
-** ./pitch -I/home/stephan/f/pitch -DembedHeader ./tool/libpitch.pitch.c
+** {"version":"0.5.0","hash":"e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8","timestamp":"2026-12-27 04:59:50.334 UTC"}
 **
-** with libpitch 0.1.0 (2026-12-26 16:38:27.328 UTC)
+** ./pitch -I/home/stephan/f/pitch -DembedHeader ./tool/libpitch.pitch.c
 */
 #if !defined(_POSIX_C_SOURCE)
 #  define _POSIX_C_SOURCE 200809L /* for fdopen() in stdio.h */
@@ -26,16 +26,16 @@
 #if !defined(NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED)
 #define NET_WANDERINGHORSE_LIBPITCH_H_INCLUDED
 #define PITCH_PACKAGE_NAME "libpitch"
-#define PITCH_LIB_VERSION "0.1.0"
-#define PITCH_LIB_VERSION_HASH "9756e8cc78ed7f308bcf352dc4585d109d75a30597ed34078167f8497490a01c"
-#define PITCH_LIB_VERSION_TIMESTAMP "2026-12-26 16:38:27.328 UTC"
-#define PITCH_LIB_CONFIG_TIMESTAMP "2026-12-26 16:41 GMT"
+#define PITCH_LIB_VERSION "0.5.0"
+#define PITCH_LIB_VERSION_HASH "e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8"
+#define PITCH_LIB_VERSION_TIMESTAMP "2026-12-27 04:59:50.334 UTC"
+#define PITCH_LIB_CONFIG_TIMESTAMP "2026-12-27 04:59 GMT"
 /*
 ** Construct PITCH_VERSION as a single string, instead of macro
 ** concatenation, so that libpitch's own amalgamation build can do:
 ** ##include -delimiter '#' "VERSION.h"
 */
-#define PITCH_VERSION "0.1.0 9756e8cc78ed7f308bcf352dc4585d109d75a30597ed34078167f8497490a01c @ 2026-12-26 16:38:27.328 UTC"
+#define PITCH_VERSION "0.5.0 e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8 @ 2026-12-27 04:59:50.334 UTC"
 #define PITCH_PLATFORM_EXT_DLL ".so"
 #define PITCH_MODULE_PATH ".:/usr/local/lib/pitch"
 /*
@@ -51,11 +51,11 @@
 ************************************************************************
 **
 ** This is the auto-generated "amalgamation build" of libpitch's
-** libpitch.h. It was amalgamated using:
+** libpitch.h. It was amalgamated using libpitch:
 **
-** ./pitch -I/home/stephan/f/pitch ./tool/libpitch.pitch.h
+** {"version":"0.5.0","hash":"e459e914b0b8e879411b29dde72064292d2f409776ae9b4bfdbe48267a832fa8","timestamp":"2026-12-27 04:59:50.334 UTC"}
 **
-** with libpitch 0.1.0 (2026-12-26 16:38:27.328 UTC)
+** ./pitch -I/home/stephan/f/pitch ./tool/libpitch.pitch.h
 */
 #define PITCH_AMALGAMATION
 /* begin file: src/pitch.h */
@@ -322,12 +322,6 @@ PITCH_EXPORT char const * pitch_rc_cstr(int rc);
 */
 PITCH_EXPORT bool pitch_rc_is_script(int rc);
 
-/**
-   Returns a string containing library version information in an
-   unspecified format. The returned bytes are static.
-*/
-PITCH_EXPORT char const * pitch_version(void);
-
 /**
    PITCH_BITNESS specifies whether the library should use 32- or 64-bit
    integer types for its size/length measurements. It's difficult to
@@ -384,6 +378,30 @@ typedef int32_t pitch_strlen_t;
 #  define PITCH_PLATFORM_IS_WASM 0
 #endif
 
+
+/**
+   Returns a string containing library version information in an
+   unspecified format. The returned bytes are static.
+*/
+PITCH_EXPORT char const * pitch_version(void);
+
+/**
+   Returns a static string with a JSON object holding version
+   info about the library:
+
+   ```
+   {
+     version: "X.Y.Z",
+     hash: "COMMIT_HASH_ID",
+     timestamp: "YYYY-MM-DD HH:mm:ss[.sss] UTC"
+   }
+   ```
+
+   If n is not NULL then it is assigned to the byte length of the
+   returned string.
+*/
+PITCH_EXPORT char const * pitch_version_json(pitch_size_t *n);
+
 /**
    Generic interface for streaming in data. Implementations must read
    (at most) *n bytes from their input, copy it to dest, assign *n to
@@ -3146,11 +3164,11 @@ PITCH_EXPORT int pitch_arg_err_if_sandboxed(pitch *pp, pitch_arg const * arg);
 
 /**
    The current pitch_api_thunk::apiVersion value.  See
-   pit
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`defined`
- 外部函数：`fdopen`
- 外部函数：`pitch_rc_is_script`
- 外部函数：`pitch_var_set`
- 外部函数：`pitch_version`
- 外部函数：`read`
- 大写宏：`GMT`
- 大写宏：`LLM`
- 大写宏：`PITCH_BITNESS`
- 大写宏：`PITCH_MAIN_INIT`
- 大写宏：`PITCH__EXPORT`
- 大写宏：`UTC`
- 大写宏：`VERSION`
- 外部类型：`Construct`
- 外部类型：`Define`
- 外部类型：`DembedHeader`
- 外部类型：`Format`
- 外部类型：`Generic`
- 外部类型：`Implementations`
- 外部类型：`It`
- 外部类型：`Returns`
- 外部类型：`See`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`YYYYMMDDx`
- 外部类型：`int32_t`
- 外部类型：`pitch`
- 外部类型：`pitch_ctor_opt`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-9e008778b7` → 本草稿移入 `cases/defect/auto-sqlite-9e008778b7/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
