// AUTO-DRAFT from sqlite/sqlite PR #3e9be231a0d8d02f0fe41e82fc1ddd67a9f97525
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
  // <<< BUG ANCHOR
#define pf printf
#define ps puts
/* …（同文件无关代码省略）… */
#define C_PP_D_CUSTOM_INSTANTIATE " -DModule.instantiateWasm "
/* …（同文件无关代码省略）… */
       "%s,"
       "$(pre-js.in.js),"
       "$(pre-js.%s.js),"
       "$(c-pp.D.%s) -Dsqlite3.wasm.base64=$(dir.dout)/%s.wasm"
       C_PP_D_CUSTOM_INSTANTIATE
       ")\n",
       zBuildName, zBuildName, zBuildName,
       zDotWasm/*null is harmless here*/);
  }

  ps("\n# --post-js=...");
/* …（同文件无关代码省略）… */
static void emit_importscripts_check(char const *zBuildName){
  /* Avoid a 3rd occurrence of the bug fixed by 65798c09a00662a3,
  ** which was (in two cases) caused by makefile refactoring and
  ** not recognized until after a release was made with the broken
  ** sqlite3-bundler-friendly.mjs (which is used by the npm
  ** subproject but is otherwise untested/unsupported): */
  pf("\t@if grep -e '^ *importScripts(' $@; "
     "then echo '$(logtag.%s) $(emo.bug)$(emo.fire): "
     "bug fixed in 65798c09a00662a3 has re-appeared'; "
     "exit 1; fi;\n", zBuildName);
}

/*
** Emits recipe lines which run $@ through $(bin.c-pp) a second time
** to optionally embed the WASM file in it.
*/
static void emit_base64_pass(char const *zBuildName){
  pf("\t@if [ x1 = 'x$(base64.wasm)' ]; then \\\n"
     "\techo '$(logtag.%s) $(emo.magic) Embedding $(out.%s.wasm) into $@ ...'; \\\n"
     "\telse \\\n"
     "\techo '$(logtag.%s) $(emo.megaphone) Not embedding WASM in JS. Pass base64.wasm=1 to do that.'; \\\n"
     "\tfi\n",
     zBuildName, zBuildName, zBuildName);
  pf("\t@mv $@ $@.in; \\\n"
     "\t$(call b.c-pp.shcmd,%s,$@.in,$@,"
     " \"--delimiter=//%%\" -Dbase64.wasm=$(base64.wasm)"
     " \"-Dsqlite3.wasm.base64=$(out.%s.wasm)\""
     "); \\\n"
     "\tchmod u+w $@;\\\n"
     /* ^^^ the build makes generated files read-only, which then breaks
        rebuild. */
     "\trm -f $@.in\n",
     zBuildName, zBuildName);
}

/*
** Emits the rules which build the WASM files for toolchain=clang for
** one bitness (32 or 64):
/* …（同文件无关代码省略）… */
     zBuildName, zBuildName, zBuildName, zBuildName, zBuildName,
     zBuildName);
  emit_importscripts_check(zBuildName);
  emit_base64_pass(zBuildName);
  if( CP_JS & pB->flags ){
    pf("\t@$(call b.cp,%s,$@,$(dir.dout))\n", zBuildName);
  }
/* …（同文件无关代码省略）… */
      pf("\t@$(call b.call.wasm-strip,%s)\n", zBuildName);
      pf("\t@$(call b.strip-js-emcc-bindings,$(logtag.%s))\n", zBuildName);

      emit_base64_pass(zBuildName);

      if( CP_JS & pB->flags ){
        /*
        ** $(bin.emcc) will write out $@ and will create a like-named
