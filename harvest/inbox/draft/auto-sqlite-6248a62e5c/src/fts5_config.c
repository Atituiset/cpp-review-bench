// AUTO-DRAFT from sqlite/sqlite PR #2f98790dd224128726c92a5771334d50fbab5f3a
#define FTS5_MAX_PAGE_SIZE (64*1024)
/* …（同文件无关代码省略）… */
    if( pgsz<32 || pgsz>FTS5_MAX_PAGE_SIZE ){
      bBadkey = 1;
    }else{
      pConfig->pgsz = pgsz;  // <<< BUG ANCHOR
    }
  }
