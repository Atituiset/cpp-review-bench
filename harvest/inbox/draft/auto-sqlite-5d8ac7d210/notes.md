# auto-sqlite-5d8ac7d210

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#8960831e63f277de66c336f06e74e5616fa4b2ad](https://github.com/sqlite/sqlite/commit/8960831e63f277de66c336f06e74e5616fa4b2ad) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-28 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 9 |
| 编译错误数（gcc syntax-only） | 15（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #8960831e63f277de66c336f06e74e5616fa4b2ad (https://github.com/sqlite/sqlite/commit/8960831e63f277de66c336f06e74e5616fa4b2ad)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 3（原始 PR diff 行 467；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 8960831e63f277de66c336f06e74e5616fa4b2ad JS build: remove some dead code. Add a way for a user to override the wasm-opt flags, and only add Emscripten-specific w :: merged fix-PR（默认候选，待 LLM/人审定真值）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -451,38 +451,24 @@ static void mk_prologue(void){
        "have been set up by now)\n", zVar);
     ps("endif");
   }
-
+  ps("more: all");
   ps("define label.unsupported-build\n"
      "$(emo.fire)$(emo.fire)$(emo.fire)Unsupported build:"
      " use at your own risk!\n"
      "endef");
-
   ps(zBanner
      /** $1 = build name */
      "b.call.wasm-strip = "
      "echo '[$(emo.b.$(1)) $(out.$(1).wasm)] $(emo.strip) wasm-strip'; "
      "$(bin.wasm-strip) $(out.$(1).wasm)\n"
   );
-
-  pf(zBanner
-     "define b.do.emcc\n"
-     /* $1 = build name */
-     "$(bin.emcc) -o $@ $(emcc.opt.full) $(emcc.flags)"
-     " $(emcc.jsflags) -sENVIRONMENT=$(emcc.environment.$(1))"
-     " $(pre-post.$(1).flags)"
-     " $(emcc.flags.$(1))"
-     " $(cflags.common) $(cflags.$(1))"
-     " $(SQLITE_OPT)"
-     " $(cflags.wasm_extra_init) $(sqlite3-wasm.c.in)\n"
-     "endef\n"
-  );
-
   {
     /* b.do.wasm-opt
     **
     ** $1 = build name
     **
-    ** Runs $(out.$(1).wasm) through $(bin.wasm-opt)
+    ** Runs $(out.$(1).wasm) through $(bin.wasm-opt) using
+    ** $(bin.wasm-opt.flags).
     */
     const char * zOptFlags =
       /*
@@ -507,7 +493,6 @@ static void mk_prologue(void){
          https://github.com/emscripten-core/emscripten/issues/28016
       */
 #endif
-      "--post-emscripten "        /* Saves roughly 12kb */
       "--strip-debug "            /* We already wasm-strip, but in
                                   ** case this environment has no
                                   ** wasm-strip... */
@@ -541,33 +526,35 @@ static void mk_prologue(void){
       ps("b.do.wasm-opt = echo '$(logtag.$(1)) wasm-opt not available'");
     }
     ps("else"); {
+      pf("bin.wasm-opt.flags ?= %s\n", zOptFlags);
+      ps("ifeq (emcc,$(toolchain))"); {
+        ps("bin.wasm-opt.flags += --post-emscripten"
+           /* Saves roughly 12kb */);
+      } ps("endif");
       ps("define b.do.wasm-opt");
-      pf(
+      ps(
         "echo '[$(emo.b.$(1)) $(out.$(1).wasm)] $(emo.wasm-opt) $(bin.wasm-opt)';\\\n"
         "\ttmpfile=$(dir.dout.$(1))/wasm-opt-tmp.$(1).wasm; \\\n"
         "\trm -f $$tmpfile; \\\n"
         "\tif $(bin.wasm-opt) $(out.$(1).wasm) "
         "-o $$tmpfile \\\n"
-        "\t\t%s; then \\\n"
+        "\t\t$(bin.wasm-opt.flags); then \\\n"
         "\t\tmv $$tmpfile $(out.$(1).wasm); \\\n"
 #if 0
         "\t\techo -n 'After wasm-opt: '; \\\n"
         "\t\tls -l $(1); \\\n"
 #endif
+        "\telse \\\n"
         /* It's very likely that the set of wasm-opt flags varies from
         ** version to version, so we'll ignore any errors here. */
-        "\telse \\\n"
         "\t\trm -f $$tmpfile; \\\n"
         "\t\techo '$(logtag.$(1)) $(emo.fire) ignoring wasm-opt failure'; \\\n"
-        "\tfi\n",
-        zOptFlags
+        "\tfi"
       );
-      ps("endef");
+      ps("endef # b.do-wasm-opt");
     }
-    ps("endif");
+    ps("endif # wasm-opt");
   }
-
-  ps("more: all");
 }
 
 /*
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`pf`
- 外部函数：`ps`
- 大写宏：`SQLITE_OPT`
- 外部类型：`After`
- 外部类型：`It`
- 外部类型：`Runs`
- 外部类型：`Saves`
- 外部类型：`Unsupported`
- 外部类型：`We`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-5d8ac7d210` → 本草稿移入 `cases/defect/auto-sqlite-5d8ac7d210/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
