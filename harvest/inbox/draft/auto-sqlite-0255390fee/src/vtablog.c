// AUTO-DRAFT from sqlite/sqlite PR #bdef3073545dc46258a02853562b4c1750c476af
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
**     SELECT * FROM t1;
**
** The schema= argument defines the schema of the virtual table.  The
** rows= argument defines the number of rows.  The command= argument is
** SQL to which the logging information is sent.  The following parameters
** are available to the command:
**
/* …（同文件无关代码省略）… */
**
********************************* COMPILING ***********************************
**
** Compile as a loadable extension using a command like one of the folowing:
**
**   (linux)    gcc -fPIC -shared vtablog.c -o vtablog.so
**   (mac)      clang -fPIC -dynamiclib vtablog.c -o vtablog.dylib
**   (windows)  cl vtablog.c -link -dll -out:vtablog.dll
*/
#ifndef TH3_VERSION
  /* These bits for separate compilation as a loadable extension, only */
/* …（同文件无关代码省略）… */
  #define ISSPACE(X) isspace((int)(X))
/* …（同文件无关代码省略）… */
  #define ATOI(X)    (int)th3atoi64(X)
#endif

/* vtablog_vtab is a subclass of sqlite3_vtab which will
** serve as the underlying representation of a vtablog virtual table
*/
/* Index of each method in vtablog_vtab.azCmd[] and azVtablogMethod[] */
#define VTABLOG_XCREATE        0
#define VTABLOG_XCONNECT       1
/* …（同文件无关代码省略）… */
#define VTABLOG_XSYNC         14
#define VTABLOG_XCOMMIT       15
#define VTABLOG_XROLLBACK     16
#define VTABLOG_XFINDFUNCTION 17
#define VTABLOG_XRENAME       18
#define VTABLOG_XSAVEPOINT    19
#define VTABLOG_XRELEASE      20
/* …（同文件无关代码省略）… */
#define VTABLOG_XINTEGRITY    22
/* …（同文件无关代码省略）… */
  "xRelease",    "xRollbackTo",  "xIntegrity"
};

typedef struct vtablog_vtab vtablog_vtab;
struct vtablog_vtab {
  sqlite3_vtab base;  /* Base class - must be first */
/* …（同文件无关代码省略）… */
/* Remove trailing whitespace from the end of string z[] */
static void vtablog_trim_whitespace(char *z){
  size_t n = strlen(z);
  while( n>0 && ISSPACE(z[n]) ) n--;
  z[n] = 0;
}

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
    rc = SQLITE_OK;
    goto done_log;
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
/* …（同文件无关代码省略）… */
static const char *vtablogCmd(vtablog_vtab *pTab, int iMethod){
  const char *zCmd = pTab->azCmd[iMethod];
  return zCmd ? zCmd : pTab->zCommand;
}
/* …（同文件无关代码省略）… */
** Run the command for method iMethod of virtual table pTab.  Return
** an error code if the command fails and relay_errors=1 is set, leaving
** the error message in pTab->base.zErrMsg.  Otherwise return SQLITE_OK.
** Errors in the default command are never relayed.
*/
static int vtablogLog(
  vtablog_vtab *pTab,
/* …（同文件无关代码省略）… */
  if( rc==SQLITE_OK ){
    pNew = sqlite3_malloc( sizeof(*pNew) );
    *ppVtab = (sqlite3_vtab*)pNew;
    if( pNew==0 ) return SQLITE_NOMEM;
    memset(pNew, 0, sizeof(*pNew));
    pNew->db = db;
    pNew->nRow = 10;
    if( zNRow ) pNew->nRow = ATOI(zNRow);
    sqlite3_str_appendf(pOut,",nrow:%d", pNew->nRow);
    pNew->zDb = sqlite3_mprintf("%s", argv[1]);
    pNew->zName = sqlite3_mprintf("%s", argv[2]);
/* …（同文件无关代码省略）… */
  char zVal[50];

  if( i<26 ){
    sqlite3_snprintf(sizeof(zVal),zVal,"%c%d", 
                     "abcdefghijklmnopqrstuvwyz"[i], pCur->iRowid);
  }else{
    sqlite3_snprintf(sizeof(zVal),zVal,"{%d}%d", i, pCur->iRowid);
  }
  sqlite3_str_appendf(pOut,"{cursor:%d, i:%d, val:\"%s\"}",
                      pCur->iCursor, i, zVal);
/* …（同文件无关代码省略）… */
      const char *z = (const char*)sqlite3_value_text(p);
      int i;
      char c;
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; (c = z[i])!=0; i++){
        if( c>=' ' && c!='\\' && c!='"' ){
/* …（同文件无关代码省略）… */
static int vtablogSync(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XSYNC, 0);
}
static int vtablogCommit(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XCOMMIT, 0);
}
static int vtablogRollback(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XROLLBACK, 0);
}
static int vtablogSavepoint(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, VTABLOG_XSAVEPOINT, pOut);
}
static int vtablogRelease(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, VTABLOG_XRELEASE, pOut);
}
/* …（同文件无关代码省略）… */
static int vtablogFindMethod(
  sqlite3_vtab *tab,
  int nArg,
  const char *zName,
  void (**pxFunc)(sqlite3_context*,int,sqlite3_value**),
  void **ppArg
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pO
