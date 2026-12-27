// AUTO-DRAFT from sqlite/sqlite PR #59e663993fb498e01a478bc24c881ca0ec6b87c8
typedef struct prefixes_cursor prefixes_cursor;
/* …（同文件无关代码省略）… */
  sqlite3_int64 iRowid;      /* The rowid */
  char *zStr;                /* Original string to be prefixed */
  int nStr;                  /* Length of the string in bytes */
};
  // <<< BUG ANCHOR
/*
/* …（同文件无关代码省略）… */
static int prefixesNext(sqlite3_vtab_cursor *cur){
  prefixes_cursor *pCur = (prefixes_cursor*)cur;
  pCur->iRowid++;
  return SQLITE_OK;
}

/* …（同文件无关代码省略）… */
  prefixes_cursor *pCur = (prefixes_cursor*)cur;
  switch( i ){
    case 0:
      sqlite3_result_text(ctx, pCur->zStr, pCur->nStr - (int)pCur->iRowid,
                          0); 
      break;
    default:
      sqlite3_result_text(ctx, pCur->zStr, pCur->nStr, 0);
/* …（同文件无关代码省略）… */
*/
static int prefixesEof(sqlite3_vtab_cursor *cur){
  prefixes_cursor *pCur = (prefixes_cursor*)cur;
  return pCur->iRowid>pCur->nStr;
}

/*
/* …（同文件无关代码省略）… */
    pCur->nStr = 0;
  }
  pCur->iRowid = 0;
  return SQLITE_OK;
}
