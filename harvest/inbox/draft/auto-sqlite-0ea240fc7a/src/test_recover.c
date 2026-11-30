// AUTO-DRAFT from sqlite/sqlite PR #18d88a276c203d0f28f8bcbeeb53b1ee73616b5e
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

        Tcl_SetObjResult(interp, Tcl_NewStringObj(zErr, -1));
      }
      res2 = sqlite3_recover_finish(pTest->p);
      assert( res2==res );
      if( res ) return TCL_ERROR;
      break;
