// AUTO-DRAFT from sqlite/sqlite PR #d7f050e758923ffe51db393ffb8bbfcd61d446c8
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <string.h>
  // <<< BUG ANCHOR
**     $api                Name of the virtual table method that provoked
**                         the command.
**
** Any other table whose name starts with the name of this virtual table
** followed by "_" and contains the text "shadow" is considered a shadow
** table.
/* …（同文件无关代码省略）… */
typedef struct vtablog_vtab vtablog_vtab;
/* …（同文件无关代码省略）… */
  char *zCommand;     /* SQL used to log API operations */
  int nRow;           /* Number of rows in the table */
  int nCursor;        /* Number of cursors created */
};

/* vtablog_cursor is a subclass of sqlite3_vtab_cursor which will
/* …（同文件无关代码省略）… */
typedef struct vtablog_cursor vtablog_cursor;
/* …（同文件无关代码省略）… */

/*
** Record a virtual table operation log entry.
*/
static void vtablogDoLog(
  sqlite3 *db,
  const char *zCmd,
  const char *zTabName,
  const char *zApiName,
  sqlite3_str *pOut
){
  sqlite3_stmt *pStmt = 0;
  int rc;
/* …（同文件无关代码省略）… */
    }
  }
  while( SQLITE_ROW==sqlite3_step(pStmt) ){}
done_log:
  sqlite3_finalize(pStmt);
  sqlite3_free(zContent);
}

/*
/* …（同文件无关代码省略）… */
  char **pzErr,
  int isCreate
){
  vtablog_vtab *pNew;
  int i;
  int rc;
  char *zSchema = 0;
  char *zNRow = 0;
  char *zCommand = 0;
  const char *zApi = isCreate ? "xCreate" : "xConnect";
  sqlite3_str *pOut = sqlite3_str_new(db);

/* …（同文件无关代码省略）… */
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
  }
  if( zSchema==0 ){
    zSchema = sqlite3_mprintf("%s","CREATE TABLE x(a,b);");
  }
/* …（同文件无关代码省略）… */
    if( zCommand ){
      pNew->zCommand = sqlite3_mprintf("%s", zCommand);
    }
    sqlite3_str_appendf(pOut, ",command:%Q", zCommand);
  }

vtablog_end_connect:
  sqlite3_str_appendchar(pOut, 1, '}');
  vtablogDoLog(db, zCommand, argv[2], zApi, pOut);
  sqlite3_free(zSchema);
  sqlite3_free(zNRow);
  sqlite3_free(zCommand);
  return rc;
}
static int vtablogCreate(
/* …（同文件无关代码省略）… */
*/
static int vtablogDisconnect(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  vtablogDoLog(pTab->db, pTab->zCommand, pTab->zName, "xDisconnect", 0);
  sqlite3_free(pTab->zDb);
  sqlite3_free(pTab->zName);
  sqlite3_free(pTab->zCommand);
  sqlite3_free(pVtab);
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
*/
static int vtablogDestroy(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  vtablogDoLog(pTab->db, pTab->zCommand, pTab->zName, "xDestroy", 0);
  sqlite3_free(pTab->zDb);
  sqlite3_free(pTab->zName);
  sqlite3_free(pTab->zCommand);
  sqlite3_free(pVtab);
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
  vtablog_cursor *pCur;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor=%d}", ++pTab->nCursor);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xOpen", pOut);
  pCur = sqlite3_malloc( sizeof(*pCur) );
  if( pCur==0 ) return SQLITE_NOMEM;
  memset(pCur, 0, sizeof(*pCur));
/* …（同文件无关代码省略）… */
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor=%d}", pCur->iCursor);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xClose", pOut);
  sqlite3_free(cur);
  return SQLITE_OK;
}


/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor=%d,old_rowid:%lld,new_rowid:%lld}",
                      pCur->iCursor, pCur->iRowid, pCur->iRowid+1);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xNext", pOut);
  pCur->iRowid++;
  return SQLITE_OK;
}

/*
/* …（同文件无关代码省略）… */
  }
  sqlite3_str_appendf(pOut,"{cursor:%d, i:%d, val:\"%s\"}",
                      pCur->iCursor, i, zVal);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xColumn", pOut);
  sqlite3_result_text(ctx, zVal, -1, SQLITE_TRANSIENT);
  return SQLITE_OK;
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor:%d, rowid:%lld}",
                      pCur->iCursor, pCur->iRowid);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xRowid", pOut);
  *pRowid = pCur->iRowid;
  return SQLITE_OK;
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc = pCur->iRowid >= pTab->nRow;
  sqlite3_str_appendf(pOut,"{cursor:%d, eof:%d}", pCur->iCursor, rc);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xEof", pOut);
  return rc;
}

/* …（同文件无关代码省略）… */
    sqlite3_str_appendf(pOut,",\n");
  }
  sqlite3_str_appendf(pOut,"]}");
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xFilter", pOut);
  pCur->iRowid = 0;
  return SQLITE_OK;
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str_appendf(pOut," orderByConsumed: %d,\n", p->orderByConsumed);
  sqlite3_str_appendf(pOut," estimatedCost:   %g,\n", p->estimatedCost);
  sqlite3_str_appendf(pOut," estimatedRows:   %lld\n}", p->estimatedRows);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xBestIndex", pOut);
  return SQLITE_OK;
}

/*
/* …（同文件无关代码省略）… */
    sqlite3_str_appendf(pOut,",\n");
  }
  sqlite3_str_appendf(pOut,"]}");
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xUpdate", pOut);
  return SQLITE_OK;
}

static int vtablogBegin(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xBegin", 0);
  return SQLITE_OK;
}
static int vtablogSync(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xSync", 0);
  return SQLITE_OK;
}
static int vtablogCommit(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xCommit", 0);
  return SQLITE_OK;
}
static int vtablogRollback(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xRollback", 0);
  return SQLITE_OK;
}
static int vtablogSavepoint(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlit
