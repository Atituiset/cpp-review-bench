// AUTO-DRAFT from sqlite/sqlite PR #4d53a1605896b4f73c2cd4d6d96bf4deef388d5a
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <ctype.h>
  // <<< BUG ANCHOR
#define B85_CLASS( c ) (((c)>='#')+((c)>'&')+((c)>='*')+((c)>'z'))
/* …（同文件无关代码省略）… */
#define IS_B85( c ) (B85_CLASS(c) & 1)
/* …（同文件无关代码省略）… */
/* Say whether input char sequence is all (base85 and/or whitespace).*/
static int allBase85( char *p, int len ){
  char c;
  while( len-- > 0 && (c = *p++) != 0 ){
    if( !IS_B85(c) && !isspace(c) ) return 0;
  }
  return 1;
}
