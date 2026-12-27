// AUTO-DRAFT from sqlite/sqlite PR #e566a80857c38ae213f9fe7474bc5a5574d1627a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdio.h>
  // <<< BUG ANCHOR
#define pf printf
/* …（同文件无关代码省略）… */
            at all is a mystery. */);
      pf("\t@$(call b.do.wasm-opt,%s)\n", zBuildName);
      pf("\t@$(call b.call.wasm-strip,%s)\n", zBuildName);
      pf("\t@$(call b.strip-js-emcc-bindings,$(logtag.%s))\n", zBuildName);

      if( CP_JS & pB->flags ){
        /*
