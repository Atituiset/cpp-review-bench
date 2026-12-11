// AUTO-DRAFT from sqlite/sqlite PR #613060922176a9813b3190e9fcfbab2392d02320
  extern int sqlite3_tryeval_init(sqlite3*,char**,const sqlite3_api_routines*);
  extern int sqlite3_wholenumber_init(sqlite3*,char**,const sqlite3_api_routines*);
  extern int sqlite3_unionvtab_init(sqlite3*,char**,const sqlite3_api_routines*);
#ifdef SQLITE_HAVE_ZLIB
  extern int sqlite3_zipfile_init(sqlite3*,char**,const sqlite3_api_routines*);
#endif
/* …（同文件无关代码省略）… */
    { "totype",                sqlite3_totype_init               },
    { "tryeval",               sqlite3_tryeval_init              },
    { "unionvtab",             sqlite3_unionvtab_init            },
    { "wholenumber",           sqlite3_wholenumber_init          },
#ifdef SQLITE_HAVE_ZLIB
    { "zipfile",               sqlite3_zipfile_init              },
