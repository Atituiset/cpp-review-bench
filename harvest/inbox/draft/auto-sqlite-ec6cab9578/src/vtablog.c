// AUTO-DRAFT from sqlite/sqlite PR #6f969cc9a2cc2327dc6a85bdc6e67cd40b16d783
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdlib.h>
  // <<< BUG ANCHOR
  #define ATOI(X)    atoi(X)
/* …（同文件无关代码省略）… */
  if( zRelay ) bRelayErr = ATOI(zRelay)!=0;
  if( zSchema==0 ){
    zSchema = sqlite3_mprintf("%s","CREATE TABLE x(a,b);");
  }
  sqlite3_str_appendf(pOut,",schema:\"%s\"", zSchema);
  rc = sqlite3_declare_vtab(db, zSchema);
/* …（同文件无关代码省略）… */
      break;
    }
    case SQLITE_BLOB: {
      int n = sqlite3_value_bytes(p);
      const unsigned char *zx = (const unsigned char*)sqlite3_value_blob(p);
      int i;
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; i<n; i++) sqlite3_str_appendf(pOut,"%02x", zx[i]);
