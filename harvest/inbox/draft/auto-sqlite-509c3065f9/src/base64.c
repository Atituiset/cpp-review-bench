// AUTO-DRAFT from sqlite/sqlite PR #b9959ed2959f195c9814221e4a714f03e86ddda4
**
** This SQLite3 extension creates a function, base64(x), which
** either: converts text x containing base64 to a returned blob;
** or converts a blob x to returned text containing base64. An
** error will be thrown for other input argument types.
**
** This code relies on UTF-8 encoding only with respect to the
** meaning of the first 128 (7-bit) codes matching that of USASCII.
/* …（同文件无关代码省略）… */
#  define deliberate_fall_through __attribute__((fallthrough));
/* …（同文件无关代码省略）… */
#define PC 0x80 /* pad character */
#define WS 0x81 /* whitespace */
#define ND 0x82 /* Not above or digit-value */
#define PAD_CHAR '='
/* …（同文件无关代码省略）… */
typedef unsigned char u8;
/* …（同文件无关代码省略）… */
#define BX_DV_PROTO(c) \
  ((((u8)(c))<0x80)? (u8)(b64DigitValues[(u8)(c)]) : ND)
#define IS_BX_DIGIT(bdp) (((u8)(bdp))<0x80)
#define IS_BX_WS(bdp) ((bdp)==WS)
#define IS_BX_PAD(bdp) ((bdp)==PC)
/* …（同文件无关代码省略）… */
static char * skipNonB64( char *s, int nc ){
  char c;
  while( nc-- > 0 && (c = *s) && !IS_BX_DIGIT(BX_DV_PROTO(c)) ) ++s;
  return s;
}
/* …（同文件无关代码省略）… */
static u8* fromBase64( char *pIn, int ncIn, u8 *pOut ){
  if( ncIn>0 && pIn[ncIn-1]=='\n' ) --ncIn;
  while( ncIn>0 && *pIn!=PAD_CHAR ){
    static signed char nboi[] = { 0, 0, 1, 2, 3 };
    char *pUse = skipNonB64(pIn, ncIn);
    unsigned long qv = 0L;
    int nbo, nac = 0, ndg = 0;
    ncIn -= (pUse - pIn);
    pIn = pUse;
    if( ncIn>=4 ){
      /* Fast path: a complete group of four base64 digits. */
      u8 d0 = BX_DV_PROTO(pIn[0]), d1 = BX_DV_PROTO(pIn[1]);
      u8 d2 = BX_DV_PROTO(pIn[2]), d3 = BX_DV_PROTO(pIn[3]);
      if( IS_BX_DIGIT(d0|d1|d2|d3) ){
        qv = (unsigned long)d0<<18 | (unsigned long)d1<<12 | d2<<6 | d3;
        pOut[0] = (qv>>16) & 0xff;
        pOut[1] = (qv>>8) & 0xff;
        pOut[2] = (qv) & 0xff;
        pOut += 3;
        pIn += 4;
        ncIn -= 4;
        continue;
      }
    }
    /* Gather up to four group positions: digits and pad characters. */
    while( nac<4 && ncIn>0 ){
      u8 bdp = BX_DV_PROTO(*pIn);
      if( IS_BX_DIGIT(bdp) ){
        qv = qv<<6 | bdp;
        ++nac;
        ++ndg;
      }else if( IS_BX_PAD(bdp) ){
        qv <<= 6;
        ++nac;
      }else if( !IS_BX_WS(bdp) ){
        /* Dark non-digits terminate the decode. */
        ncIn = 0;
        break;
      }
      ++pIn;
      --ncIn;
    }
    qv <<= 6*(4-nac);
    nbo = nboi[ndg];
    switch( nbo ){
    case 3:
      pOut[2] = (qv) & 0xff;
      deliberate_fall_through; /* FALLTHRU */
    case 2:
      pOut[1] = (qv>>8) & 0xff;
      deliberate_fall_through; /* FALLTHRU */
    case 1:
      pOut[0] = (qv>>16) & 0xff;
      break;
    }
    pOut += nbo;
  }
  return pOut;
}
/* …（同文件无关代码省略）… */
    nb = (int)(fromBase64(cBuf, nc, bBuf) - bBuf);
    sqlite3_result_blob(context, bBuf, nb, sqlite3_free);
    break;
  default:
    sqlite3_result_error(context, "base64 accepts only blob or text", -1);
    return;
