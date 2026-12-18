// AUTO-DRAFT from sqlite/sqlite PR #52919068c2239b34bb6e9c99218a54671a78cf52
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
  // <<< BUG ANCHOR
    const char *zEnd;
    TESTONLY(int rcp);            /* Return code from sqlite3_prepare() */

    assert( db->init.busy );
    db->init.iDb = iDb;

/* …（同文件无关代码省略）… */
  {
    char *zSql;
    zSql = sqlite3MPrintf(db, 
        "SELECT*FROM\"%w\".%s %sORDER BY rowid",
        db->aDb[iDb].zDbSName, zSchemaTabName,
        sqlite3BtreeIsReadonly(db->aDb[iDb].pBt)?"WHERE type<>'trigger'":"");
#ifndef SQLITE_OMIT_AUTHORIZATION
    {
      sqlite3_xauth xAuth;
