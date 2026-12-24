# auto-sqlite-cb8671cd15

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984](https://github.com/sqlite/sqlite/commit/8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-24 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 5 |
| 编译错误数（gcc syntax-only） | 7（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984 (https://github.com/sqlite/sqlite/commit/8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8fb239e5e27c4dcaf6fd3dfb5038fcd6cf625984 Initial port of the /fiddle app from Emscripten to plain clang. :: PR 修复动作推断：修复前解引用（疑似缺判空）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -12,13 +12,19 @@
 **
 ** A minimal <stdio.h> for the non-Emscripten WASM build, implemented
 ** by wasm-stdio.c.  The library uses these only when built with
-** SQLITE_DEBUG.  Test programs such as speedtest1 also use them.
+** SQLITE_DEBUG.  Test programs such as speedtest1, and fiddle, also use
+** them.
 */
 #ifndef WASM_LIBC_STDIO_H
 #define WASM_LIBC_STDIO_H
 #include <stddef.h>
 #include <stdarg.h>
+#define EOF (-1)
+#define SEEK_SET 0
+#define SEEK_END 2
+#define FILENAME_MAX 512
 typedef struct FILE FILE;
+extern FILE *stdin;
 extern FILE *stderr;
 extern FILE *stdout;
 int fprintf(FILE*, const char*, ...);
@@ -32,4 +38,10 @@ int puts(const char*);
 int putchar(int);
 FILE *fopen(const char*, const char*);
 int fclose(FILE*);
+size_t fread(void*, size_t, size_t, FILE*);
+char *fgets(char*, int, FILE*);
+int fgetc(FILE*);
+int fseek(FILE*, long, int);
+long ftell(FILE*);
+void rewind(FILE*);
 #endif /* WASM_LIBC_STDIO_H */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`fclose`
- 外部函数：`fopen`
- 外部函数：`fprintf`
- 外部函数：`putchar`
- 大写宏：`FILE`
- 大写宏：`SQLITE_DEBUG`
- 大写宏：`WASM`
- 外部类型：`Emscripten`
- 外部类型：`FILE`
- 外部类型：`Test`
- 外部类型：`The`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-cb8671cd15` → 本草稿移入 `cases/defect/auto-sqlite-cb8671cd15/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
