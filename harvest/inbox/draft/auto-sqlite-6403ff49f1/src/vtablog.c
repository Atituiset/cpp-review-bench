// AUTO-DRAFT from sqlite/sqlite PR #26563c31ce0a79b6253e69545793c23c9d4be4ae
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
**     $api                Name of the virtual table method that provoked
**                         the command.
**
** Errors in the command are normally ignored.  If the relay_errors=1
** argument is given together with command=, then an error in the command
** becomes an error of the virtual table method that ran it, and so is
** relayed to the statement that invoked that method.  Errors in the
** command run by xDisconnect, xEof, and xFindFunction are still ignored,
** since those methods have no way to report an error.
**
** Any other table whose name starts with the name of this virtual table
** followed by "_" and contains the text "shadow" is considered a shadow
/* …（同文件无关代码省略）… */
  #define ISSPACE(X) isspace((int)(X))
  #define ATOI(X)    atoi(X)
/* …（同文件无关代码省略）… */
/* vtablog_vtab is a subclass of sqlite3_vtab which will
** serve as the underlying representation of a vtablog virtual table
*/
typedef struct vtablog_vtab vtablog_vtab;
struct vtablog_vtab {
  sqlite3_vtab base;  /* Base class - must be first */
  sqlite3 *db;        /* The database connection */
  char *zDb;          /* Schema name.  argv[1] of xConnect/xCreate */
  char *zName;        /* Table name.  argv[2] of xConnect/xCreate */
  char *zCommand;     /* SQL used to log API operations */
  int nRow;           /* Number of rows in the table */
  int nCursor;        /* Number of cursors created */
  int bRelayErr;      /* Relay errors in zCommand to the caller */
};

/* vtablog_cursor is a subclass of sqlite3_vtab_cursor which will
/* …（同文件无关代码省略）… */
static const char *vtablog_skip_whitespace(const char *z){
  while( ISSPACE(z[0]) ) z++;
  return z;
}
/* …（同文件无关代码省略）… */
static void vtablog_trim_whitespace(char *z){
  size_t n = strlen(z);
  while( n>0 && ISSPACE(z[n]) ) n--;
  z[n] = 0;
}
/* …（同文件无关代码省略）… */
static void vtablog_dequote(char *z){
  int j;
  char cQuote = z[0];
  size_t i, n;

  if( cQuote!='\'' && cQuote!='"' ) return;
  n = strlen(z);
  if( n<2 || z[n-1]!=z[0] ) return;
  for(i=1, j=0; i<n-1; i++){
    if( z[i]==cQuote && z[i+1]==cQuote ) i++;
    z[j++] = z[i];
  }
  z[j] = 0;
}

/* Check to see if the string is of the form:  "TAG = VALUE" with optional
** whitespace before and around tokens.  If it is, return a pointer to the
** first character of VALUE.  If it is not, return NULL.
*/
static const char *vtablog_parameter(const char *zTag, int nTag, const char *z){
  z = vtablog_skip_whitespace(z);
  if( strncmp(zTag, z, nTag)!=0 ) return 0;
  z = vtablog_skip_whitespace(z+nTag);
  if( z[0]!='=' ) return 0;
  return vtablog_skip_whitespace(z+1);
}

/* Decode a parameter that requires a dequoted string.
**
** Return non-zero on an error.
*/
static int vtablog_string_parameter(
  char **pzErr,            /* Leave the error message here, if there is one */
  const char *zParam,      /* Parameter we are checking for */
  const char *zArg,        /* Raw text of the virtual table argment */
  char **pzVal             /* Write the dequoted string value here */
){
  const char *zValue;
  zValue = vtablog_parameter(zParam,(int)strlen(zParam),zArg);
  if( zValue==0 ) return 0;
  if( *pzVal ){
    *pzErr = sqlite3_mprintf("more than one '%s' parameter", zParam);
    return 1;
  }
  *pzVal = sqlite3_mprintf("%s", zValue);
  if( *pzVal==0 ){
    *pzErr = sqlite3_mprintf("out of memory");
    return 1;
  }
  vtablog_trim_whitespace(*pzVal);
  vtablog_dequote(*pzVal);
  return 0;
}

/*
/* …（同文件无关代码省略）… */
static int vtablogDoLog(
  sqlite3 *db,
  const char *zCmd,
  const char *zTabName,
  const char *zApiName,
  sqlite3_str *pOut,
  char **pzErr            /* Write errors here.  NULL to ignore errors */
){
  sqlite3_stmt *pStmt = 0;
  int rc;
  int i;
  char *zContent = pOut ? sqlite3_str_finish(pOut) : 0;

  if( zCmd==0 ){
    zCmd = "SELECT th3puts(format('%s.%s():%s',$table,$api,$content));";
  }
  rc = sqlite3_prepare_v2(db, zCmd, -1, &pStmt, 0);
  if( rc!=SQLITE_OK || pStmt==0 ){
    goto done_log;
  }
  i = sqlite3_bind_parameter_index(pStmt, "$table");
  if( i ){
    sqlite3_bind_text(pStmt, i, zTabName, -1, SQLITE_STATIC);
  }
  i = sqlite3_bind_parameter_index(pStmt, "$api");
  if( i ){
    sqlite3_bind_text(pStmt, i, zApiName, -1, SQLITE_STATIC);
  }
  if( zContent!=0 ){
    i = sqlite3_bind_parameter_index(pStmt, "$content");
    if( i ){
      size_t n = strlen(zContent);
      while( n>0 && ISSPACE(zContent[n-1]) ) n--;
      sqlite3_bind_text(pStmt, i, zContent, (int)n, sqlite3_free);
      zContent = 0;
    }
  }
  while( SQLITE_ROW==sqlite3_step(pStmt) ){}
  rc = sqlite3_reset(pStmt);
done_log:
  if( rc!=SQLITE_OK && pzErr ){
    sqlite3_free(*pzErr);
    *pzErr = sqlite3_mprintf("%s", sqlite3_errmsg(db));
  }
  sqlite3_finalize(pStmt);
  sqlite3_free(zContent);
  return pzErr ? rc : SQLITE_OK;
}

/*
** Run the command for method zApiName of virtual table pTab.  Return
** an error code if the command fails and relay_errors=1 is set, leaving
** the error message in pTab->base.zErrMsg.  Otherwise return SQLITE_OK.
*/
static int vtablogLog(
  vtablog_vtab *pTab,
  const char *zApiName,
  sqlite3_str *pOut
){
  return vtablogDoLog(pTab->db, pTab->zCommand, pTab->zName, zApiName, pOut,
                      pTab->bRelayErr ? &pTab->base.zErrMsg : 0);
}

/*
/* …（同文件无关代码省略）… */
  int isCreate
){
  vtablog_vtab *pNew = 0;
  int i;
  int rc;
  int bRelayErr = 0;
  char *zSchema = 0;
  char *zNRow = 0;
  char *zCommand = 0;
  char *zRelay = 0;
  const char *zApi = isCreate ? "xCreate" : "xConnect";
  sqlite3_str *pOut = sqlite3_str_new(db);

  sqlite3_str_appendf(pOut, "{argc:%d,\n argv:[", argc);
  for(i=0; i<argc; i++){
    if( argv[i] ){
/* …（同文件无关代码省略）… */

  for(i=3; i<argc; i++){
    const char *z = argv[i];
    if( vtablog_string_parameter(pzErr, "schema", z, &zSchema) ){
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
    if( vtablog_string_parameter(pzErr, "rows", z, &zNRow) ){
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
    if( vtablog_string_parameter(pzErr, "command", z, &zCommand) ){
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
    if( vtablog_string_parameter(pzErr, "relay_errors", z, &zRelay) ){
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
  }
  if( zRelay && zCommand ) bRelayErr = ATOI(zRelay)!=0;
  if( zSchema==0 ){
    zSchema = sqlite3_mprintf("%s","CREATE TABLE x(a,b);");
  }
/* …（同文件无关代码省略）… */
    sqlite3_str_appendf(pOut,",nrow:%d", pNew->nRow);
    pNew->zDb = sqlite3_mprintf("%s", argv[1]);
    pNew->zName = sqlite3_mprintf("%s", argv[2]);
    if( zCommand ){
      pNew->zCommand = sqlite3_mprintf("%s", zCommand);
    }
    pNew->bRelayErr = bRelayErr;
    sqlite3_str_appendf(pOut, ",command:%Q", zCommand);
    sqlite3_str_appendf(pOut, ",relay_errors:%d", bRelayErr);
  }

vtablog_end_connect:
  sqlite3_str_appendchar(pOut, 1, '}');
  if( rc==SQLITE_OK && bRelayErr ){
    rc = vtablogDoLog(db, zCommand, argv[2], zApi, pOut, pzErr);
    if( rc!=SQLITE_OK ){
      /* SQLite does not call xDisconnect after a failed constructor */
      sqlite3_free(pNew->zDb);
      sqlite3_free(pNew->zName);
      sqlite3_free(pNew->zCommand);
      sqlite3_free(pNew);
      *ppVtab = 0;
    }
  }else{
    vtablogDoLog(db, zCommand, argv[2], zApi, pOut, 0);
  }
  sqlite3_free(zSchema);
  sqlite3_free(zNRow);
  sqlite3_free(zCommand);
  sqlite3_free(zRelay);
  return rc;
}
static int vtablogCreate(
/* …（同文件无关代码省略）… */
*/
static int vtablogDisconnect(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  vtablogDoLog(pTab->db, pTab->zCommand, pTab->zName, "xDisconnect", 0, 0);
  sqlite3_free(pTab->zDb);
  sqlite3_free(pTab->zName);
  sqlite3_free(pTab->zCommand);
  sqlite3_free(pTab->base.zErrMsg);
  sqlite3_free(pVtab);
  return SQLITE_OK;
}

/* …（同文件无关代码省略）… */
*/
static int vtablogDestroy(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  int rc = vtablogLog(pTab, "xDestroy", 0);
  if( rc!=SQLITE_OK ){
    /* The DROP TABLE fails and the table remains in use */
    return rc;
  }
  sqlite3_free(pTab->zDb);
  sqlite3_free(pTab->zName);
  sqlite3_free(pTab->zCommand);
  sqlite3_free(pTab->base.zErrMsg);
  sqlite3_free(pVtab);
  return SQLITE_OK;
}

/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{cursor=%d}", ++pTab->nCursor);
  rc = vtablogLog(pTab, "xOpen", pOut);
  if( rc!=SQLITE_OK ) return rc;
  pCur = sqlite3_malloc( sizeof(*pCur) );
  if( pCur==0 ) return SQLITE_NOMEM;
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{cursor=%d}", pCur->iCursor);
  rc = vtablogLog(pTab, "xClose", pOut);
  sqlite3_free(cur);
  return rc;
}
/* …（同文件无关代码省略）… */
  sqlite3_str_appendf(pOut,"{cursor=%d,old_rowid:%lld,new_rowid:%lld}",
                      pCur->iCursor, pCur->iRowid, pCur->iRowid+1);
  pCur->iRowid++;
  return vtablogLog(pTab, "xNext", pOut);
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str_appendf(pOut,"{cursor:%d, i:%d, val:\"%s\"}",
                      pCur->iCursor, i, zVal);
  sqlite3_result_text(ctx, zVal, -1, SQLITE_TRANSIENT);
  return vtablogLog(pTab, "xColumn", pOut);
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str_appendf(pOut,"{cursor:%d, rowid:%lld}",
                      pCur->iCursor, pCur->iRowid);
  *pRowid = pCur->iRowid;
  return vtablogLog(pTab, "xRowid", pOut);
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc = pCur->iRowid >= pTab->nRow;
  sqlite3_str_appendf(pOut,"{cursor:%d, eof:%d}", pCur->iCursor, rc);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xEof", pOut, 0);
  return rc;
}

/* …（同文件无关代码省略）… */
  }
  sqlite3_str_appendf(pOut,"]}");
  pCur->iRowid = 0;
  return vtablogLog(pTab, "xFilter", pOut);
}

/*
/* …（同文件无关代码省略）… */
  sqlite3_str_appendf(pOut," orderByConsumed: %d,\n", p->orderByConsumed);
  sqlite3_str_appendf(pOut," estimatedCost:   %g,\n", p->estimatedCost);
  sqlite3_str_appendf(pOut," estimatedRows:   %lld\n}", p->estimatedRows);
  return vtablogLog(pTab, "xBestIndex", pOut);
}

/*
/* …（同文件无关代码省略）… */
    sqlite3_str_appendf(pOut,",\n");
  }
  sqlite3_str_appendf(pOut,"]}");
  return vtablogLog(pTab, "xUpdate", pOut);
}

static int vtablogBegin(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, "xBegin", 0);
}
static int vtablogSync(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, "xSync", 0);
}
static int vtablogCommit(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, "xCommit", 0);
}
static int vtablogRollback(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, "xRollback", 0);
}
static int vtablogSavepoint(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, "xSavepoint", pOut);
}
static int vtablogRelease(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, "xRelease", pOut);
}
static int vtablogRollbackTo(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, "xRollbackTo", pOut);
}

static int vtablogFindMethod(
  sqlite3_vtab *tab,
  int nArg,
  const char *zName,
  void (**pxFunc)(sqlite3_context*,int,sqlite3_value**),
  void **ppArg
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{nArg:%d, zName:\"%s\"}", nArg, zName);
  vtablogDoLog(db, pTab->zCommand, pTab->zName, "xFindMethod", pOut, 0);
  return SQLITE_OK;
}
static int vtablogRename(sqlite3_vtab *tab, const char *zNew){
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{zNew:\"%s\"}", zNew);
  rc = vtablogLog(pTab, "xRename", pOut);
  if( rc!=SQLITE_OK ) return rc;
  sqlite3_free(pTab->zName);
  pTab->zName = sqlite3_mprintf("%s", zNew);
/* …（同文件无关代码省略）… */
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{zSchema:%d, zTabName:\"%s\", mFlags=%d}",
                      zSchema, zTabName, mFlags);
  return vtablogLog(pTab, "xIntegrity", pOut);
}

/*
