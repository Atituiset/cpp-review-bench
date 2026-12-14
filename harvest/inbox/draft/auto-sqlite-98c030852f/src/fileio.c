// AUTO-DRAFT from sqlite/sqlite PR #d146e62996fff4617055efe17077e1fb07ef19ad
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
  // <<< BUG ANCHOR
#  define chmod(path,mode) fileio_chmod(path,mode)
/* …（同文件无关代码省略）… */
static wchar_t *winUtf8To16(const char *zText){
  int nChar;
  wchar_t *zWideText;

  nChar = MultiByteToWideChar(CP_UTF8, 0, zText, -1, NULL, 0);
  if( nChar==0 ){
    return 0;
  }
  zWideText = sqlite3_malloc64(nChar*sizeof(WCHAR) );
  if( zWideText==0 ){
    return 0;
  }
  nChar = MultiByteToWideChar(CP_UTF8, 0, zText, -1, zWideText,
                                nChar);
  if( nChar==0 ){
    sqlite3_free(zWideText);
    zWideText = 0;
  }
  return zWideText;
}
/* …（同文件无关代码省略）… */
static int fileio_chmod(const char *zPath, int pmode){
  int rc;
  wchar_t *b1 = winUtf8To16(zPath);
  if( b1==0 ) return -1;
  rc = _wchmod(b1, pmode);
  sqlite3_free(b1);
  return rc;
}
/* …（同文件无关代码省略）… */
          rc = 1;
        }
      }
      fclose(out);
      if( rc==0 && mode && chmod(zFile, mode & 0777) ){
        rc = 1;
      }
