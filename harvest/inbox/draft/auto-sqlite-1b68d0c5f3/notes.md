# auto-sqlite-1b68d0c5f3

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525](https://github.com/sqlite/sqlite/commit/3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-18 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 16 |
| 编译错误数（gcc syntax-only） | 24（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525 (https://github.com/sqlite/sqlite/commit/3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 661；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525 Remove the unused base64-wasm-files support. It's an interesting capability but has appalling load-time memory costs so  :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -658,11 +658,10 @@ static void mk_pre_post(char const *zBuildName, BuildDef const * pB){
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
@@ -794,29 +793,6 @@ static void emit_importscripts_check(char const *zBuildName){
      "exit 1; fi;\n", zBuildName);
 }
 
-/*
-** Emits recipe lines which run $@ through $(bin.c-pp) a second time
-** to optionally embed the WASM file in it.
-*/
-static void emit_base64_pass(char const *zBuildName){
-  pf("\t@if [ x1 = 'x$(base64.wasm)' ]; then \\\n"
-     "\techo '$(logtag.%s) $(emo.magic) Embedding $(out.%s.wasm) into $@ ...'; \\\n"
-     "\telse \\\n"
-     "\techo '$(logtag.%s) $(emo.megaphone) Not embedding WASM in JS. Pass base64.wasm=1 to do that.'; \\\n"
-     "\tfi\n",
-     zBuildName, zBuildName, zBuildName);
-  pf("\t@mv $@ $@.in; \\\n"
-     "\t$(call b.c-pp.shcmd,%s,$@.in,$@,"
-     " \"--delimiter=//%%\" -Dbase64.wasm=$(base64.wasm)"
-     " \"-Dsqlite3.wasm.base64=$(out.%s.wasm)\""
-     "); \\\n"
-     "\tchmod u+w $@;\\\n"
-     /* ^^^ the build makes generated files read-only, which then breaks
-        rebuild. */
-     "\trm -f $@.in\n",
-     zBuildName, zBuildName);
-}
-
 /*
 ** Emits the rules which build the WASM files for toolchain=clang for
 ** one bitness (32 or 64):
@@ -971,7 +947,6 @@ static void emit_clang_build(char const *zBuildName, BuildDef const *pB,
      zBuildName, zBuildName, zBuildName, zBuildName, zBuildName,
      zBuildName);
   emit_importscripts_check(zBuildName);
-  emit_base64_pass(zBuildName);
   if( CP_JS & pB->flags ){
     pf("\t@$(call b.cp,%s,$@,$(dir.dout))\n", zBuildName);
   }
@@ -1102,8 +1077,6 @@ static void mk_lib_mode(const char *zBuildName, const BuildDef * pB){
       pf("\t@$(call b.call.wasm-strip,%s)\n", zBuildName);
       pf("\t@$(call b.strip-js-emcc-bindings,$(logtag.%s))\n", zBuildName);
 
-      emit_base64_pass(zBuildName);
-
       if( CP_JS & pB->flags ){
         /*
         ** $(bin.emcc) will write out $@ and will create a like-named
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`bitness`
- 外部函数：`importScripts`
- 外部函数：`mjs`
- 外部函数：`pf`
- 外部函数：`ps`
- 外部函数：`was`
- 大写宏：`CP_JS`
- 大写宏：`WASM`
- 外部类型：`Avoid`
- 外部类型：`DModule`
- 外部类型：`Dbase64`
- 外部类型：`Dsqlite3`
- 外部类型：`Embedding`
- 外部类型：`Emits`
- 外部类型：`Not`
- 外部类型：`Pass`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-1b68d0c5f3` → 本草稿移入 `cases/defect/auto-sqlite-1b68d0c5f3/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
