// AUTO-DRAFT from sqlite/sqlite PR #f0ab268cc5c8920f79a989dc2ddf03450dfd3ff0
#define PC 0x80 /* pad character */
#define WS 0x81 /* whitespace */
/* …（同文件无关代码省略）… */
typedef unsigned char u8;
/* …（同文件无关代码省略）… */
= "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  // <<< BUG ANCHOR
#define BX_DV_PROTO(c) \
  ((((u8)(c))<0x80)? (u8)(b64DigitValues[(u8)(c)]) : 0x80)
#define IS_BX_DIGIT(bdp) (((u8)(bdp))<0x80)
#define IS_BX_WS(bdp) ((bdp)==WS)
#define IS_BX_PAD(bdp) ((bdp)==PC)
