// AUTO-DRAFT from sqlite/sqlite PR #2ac0b13778918b04ea75f04a6e144d83a80ce889
#define IdChar(C)  ((sqlite3CtypeMap[(unsigned char)C]&0x46)!=0)
/* …（同文件无关代码省略）… */
#define tkWS      1
#define tkOTHER   2
/* …（同文件无关代码省略）… */
      case '\r':
      case '\t':
      case '\n':
      case '\f': {  /* White space is ignored */
        token = tkWS;
        break;
/* …（同文件无关代码省略）… */
        token = tkOTHER;
        break;
      }
      case '(': {
        nParen++;
        token = tkOTHER;
/* …（同文件无关代码省略）… */
#ifdef SQLITE_EBCDIC
        unsigned char c;
#endif
        if( IdChar((u8)*zSql) ){  // <<< BUG ANCHOR
          /* Keywords and unquoted identifiers */
          int nId;
          for(nId=1; IdChar(zSql[nId]); nId++){}
