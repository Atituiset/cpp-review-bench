// AUTO-DRAFT from sqlite/sqlite PR #34975cd68054030c1bc68776cdc02e38c51e5897
  ExprList *pList;           /* List of operands to the LIKE operator */
  u8 c;                      /* One character in z[] */
  int cnt;                   /* Number of non-wildcard prefix characters */
  u8 wc[4];                  /* Wildcard characters */
  sqlite3 *db = pParse->db;  /* Database connection */
  sqlite3_value *pVal = 0;
/* …（同文件无关代码省略）… */
    ** different encoding. */
    cnt = 0;
    while( (c=z[cnt])!=0 && c!=wc[0] && c!=wc[1] && c!=wc[2] ){
      cnt++;
      if( c==wc[3] && z[cnt]>0 && z[cnt]<0x80 ){
        cnt++;
/* …（同文件无关代码省略）… */
          cnt = (int)(z2-z);
        }
      }
    }

    /* The optimization is possible only if either (1a) the pattern does not
