// AUTO-DRAFT from sqlite/sqlite PR #cff504ad5741ab68aa158922357f86496ccd2a5d
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

int sqlite3ReadOnlyShadowTables(sqlite3 *db){
#ifndef SQLITE_OMIT_VIRTUALTABLE
  if( (db->flags & SQLITE_Defensive)!=0
   && db->pVtabCtx==0
   && db->nVdbeExec==0
   && !sqlite3VtabInSync(db)
  ){
    return 1;
  }
#endif
  return 0;
}
/* …（同文件无关代码省略）… */
  pDb = &db->aDb[iDb];

  assert( pTab!=0 );
  if( db->init.busy==0 ){
    if( (sqlite3StrNICmp(pTab->zName, "sqlite_", 7)==0 && pTblName!=0)
     || ((pTab->tabFlags & TF_Shadow)!=0 && sqlite3ReadOnlyShadowTables(db))
