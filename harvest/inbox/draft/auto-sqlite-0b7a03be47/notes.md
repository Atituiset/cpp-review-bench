# auto-sqlite-0b7a03be47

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
| 外部依赖数（dep_count） | 69 |
| 编译错误数（gcc syntax-only） | 113（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #f88870b9f8778e74d53be3a00e850de8c2c256d6 (https://github.com/sqlite/sqlite/commit/f88870b9f8778e74d53be3a00e850de8c2c256d6)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 6（原始 PR diff 行 871；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT f88870b9f8778e74d53be3a00e850de8c2c256d6 JS/WASM: now builds without Emscripten by default, using any compatible clang (including the one provided by Emscripten' :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -73,6 +73,8 @@ enum BuildDefFlags {
   F_NODEJS           = 1<<5,
   /* Indicates a wasmfs build (untested and unsupported). */
   F_WASMFS           = 1<<6,
+  /* Indicates a speedtest1 build, as opposed to a library build. */
+  F_SPEEDTEST1       = 1<<7,
 
   /*
   ** Which compiled files from $(dir.dout)/buildName/*.{js,mjs,wasm}
@@ -298,10 +300,10 @@ const BuildDefs oBuildDefs = {
     .zEmccExtra  = 0,
     .zEnv        = 0,
     .zDeps       =
-    "$(speedtest1.c.in)"
+    "$(speedtest1.c.in) $(sqlite3-wasm.c.deps)"
     " $(EXPORTED_FUNCTIONS.speedtest1)",
     .zIfCond     = 0,
-    .flags       = CP_ALL
+    .flags       = CP_ALL | F_SPEEDTEST1
   },
 
  /* speedtest1 64-bit */
@@ -327,10 +329,10 @@ const BuildDefs oBuildDefs = {
     .zEmccExtra  = 0,
     .zEnv        = 0,
     .zDeps       =
-    "$(speedtest1.c.in)"
+    "$(speedtest1.c.in) $(sqlite3-wasm.c.deps)"
     " $(EXPORTED_FUNCTIONS.speedtest1)",
     .zIfCond     = 0,
-    .flags       = CP_ALL | F_NOT_IN_ALL
+    .flags       = CP_ALL | F_SPEEDTEST1 | F_64BIT | F_NOT_IN_ALL
   },
 
   /*
@@ -465,7 +467,7 @@ static void mk_prologue(void){
   pf(zBanner
      "define b.do.emcc\n"
      /* $1 = build name */
-     "$(bin.emcc) -o $@ $(emcc_opt_full) $(emcc.flags)"
+     "$(bin.emcc) -o $@ $(emcc.opt.full) $(emcc.flags)"
      " $(emcc.jsflags) -sENVIRONMENT=$(emcc.environment.$(1))"
      " $(pre-post.$(1).flags)"
      " $(emcc.flags.$(1))"
@@ -656,11 +658,10 @@ static void mk_pre_post(char const *zBuildName, BuildDef const * pB){
        "%s,"
        "$(pre-js.in.js),"
        "$(pre-js.%s.js),"
-       "$(c-pp.D.%s) -Dsqlite3.wasm.base64=$(dir.dout)/%s.wasm"
+       "$(c-pp.D.%s)"
        C_PP_D_CUSTOM_INSTANTIATE
        ")\n",
-       zBuildName, zBuildName, zBuildName,
-       zDotWasm/*null is harmless here*/);
+       zBuildName, zBuildName, zBuildName);
   }
 
   ps("\n# --post-js=...");
@@ -707,18 +708,20 @@ static void mk_pre_post(char const *zBuildName, BuildDef const * pB){
   ps("\n# --pre/post misc...");
   /* Combined flags for use with emcc... */
   pf("pre-post.%s.flags = "
-     "--extern-pre-js=$(sqlite3-license-version.js) "
+     "--extern-pre-js=$(sqlite3-license-version%s.js) "
      "--pre-js=$(pre-js.%s.js) "
      "--post-js=$(post-js.%s.js) "
      "--extern-post-js=$(extern-post-js.%s.js)\n",
-     zBuildName, zBuildName, zBuildName, zBuildName);
+     zBuildName, pB ? "" : ".emcc",
+     zBuildName, zBuildName, zBuildName);
 
   /* Set up deps... */
   pf("pre-post.%s.deps = "
      "$(pre-post-jses.common.deps) "
      "$(post-js.%s.js) $(extern-post-js.%s.js) "
-     "$(dir.tmp)/pre-js.%s.js\n",
-     zBuildName, zBuildName, zBuildName, zBuildName);
+     "$(dir.tmp)/pre-js.%s.js%s\n",
+     zBuildName, zBuildName, zBuildName, zBuildName,
+     pB ? "" : " $(sqlite3-license-version.emcc.js)");
   pf("# End --pre/--post flags for %s%s", zBuildName, zBanner);
 }
 
@@ -763,6 +766,193 @@ static void emit_api_js(char const *zBuildName){
      zBuildName);
 }
 
+/*
+** Emits the final recipe line for building $(out.BUILDNAME.js).
+*/
+static void emit_done(char const *zBuildName, BuildDef const *pB){
+  pf("\t@$(call b.echo,%s,$(emo.done) done!%s)\n",
+     zBuildName,
+     (F_UNSUPPORTED & pB->flags)
+     ? " $(label.unsupported-build)"
+     : "");
+}
+
+/*
+** Emits a recipe line which fails if the bug fixed by
+** 65798c09a00662a3 has re-appeared in $@.
+*/
+static void emit_importscripts_check(char const *zBuildName){
+  /* Avoid a 3rd occurrence of the bug fixed by 65798c09a00662a3,
+  ** which was (in two cases) caused by makefile refactoring and
+  ** not recognized until after a release was made with the broken
+  ** sqlite3-bundler-friendly.mjs (which is used by the npm
+  ** subproject but is otherwise untested/unsupported): */
+  pf("\t@if grep -e '^ *importScripts(' $@; "
+     "then echo '$(logtag.%s) $(emo.bug)$(emo.fire): "
+     "bug fixed in 65798c09a00662a3 has re-appeared'; "
+     "exit 1; fi;\n", zBui
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`build`
- 外部函数：`ifeq`
- 外部函数：`importScripts`
- 外部函数：`instantiateWasm`
- 外部函数：`intantiateWasm`
- 外部函数：`mjs`
- 外部函数：`pf`
- 外部函数：`ps`
- 外部函数：`was`
- 大写宏：`BUILDNAME`
- 大写宏：`CP_ALL`
- 大写宏：`CP_JS`
- 大写宏：`CP_WASM`
- 大写宏：`EXPORTED_FUNCTIONS`
- 大写宏：`F_64BIT`
- 大写宏：`F_ESM`
- 大写宏：`F_NODEJS`
- 大写宏：`F_NOT_IN_ALL`
- 大写宏：`F_UNSUPPORTED`
- 大写宏：`F_WASMFS`
- 大写宏：`MAKEFILE_LIST`
- 大写宏：`MANY`
- 大写宏：`OPFS`
- 大写宏：`SQLITE_OPT`
- 大写宏：`WASM`
- 外部类型：`Add`
- 外部类型：`After`
- 外部类型：`All`
- 外部类型：`Amend`
- 外部类型：`Avoid`
- 外部类型：`Begin`
- 外部类型：`Build`
- 外部类型：`BuildDef`
- 外部类型：`Combined`
- 外部类型：`Comments`
- 外部类型：`Compress`
- 外部类型：`DModule`
- 外部类型：`Dbase64`
- 外部类型：`Dsqlite3`
- 外部类型：`Dunsupported`
- 外部类型：`Embedding`
- 外部类型：`Emit`
- 外部类型：`Emits`
- 外部类型：`End`
- 外部类型：`Extra`
- 外部类型：`Flags`
- 外部类型：`For`
- 外部类型：`Indicates`
- 外部类型：`It`
- 外部类型：`Module`
- 外部类型：`Not`
- 外部类型：`Optimization`
- 外部类型：`Oz`
- 外部类型：`Pass`
- 外部类型：`Performance`
- 外部类型：`Post`
- 外部类型：`Runs`
- 外部类型：`Saves`
- 外部类型：`See`
- 外部类型：`Set`
- 外部类型：`Setting`
- 外部类型：`That`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`Unsupported`
- 外部类型：`We`
- 外部类型：`Which`
- 外部类型：`Why`
- 外部类型：`With`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-0b7a03be47` → 本草稿移入 `cases/defect/auto-sqlite-0b7a03be47/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
