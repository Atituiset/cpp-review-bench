// AUTO-DRAFT from sqlite/sqlite PR #bffa8e02d334d16a552ec0abcc09eaf65a3e72a0
  /* Because keywords GENERATE ALWAYS can be converted into identifiers
  ** by the parser, we can sometimes end up with a typename that ends
  ** with "generated always".  Check for this case and omit the surplus
  ** text. */
  if( sType.n>=16 && sqlite3_strnicmp(sType.z+(sType.n-6),"always",6)==0 ){
    u32 nType = sType.n - 6;
    while( ALWAYS(nType>0) && sqlite3Isspace(sType.z[nType-1]) ) nType--;
    if( nType>=9 && nType<(sType.n - 6)  // <<< BUG ANCHOR
     && sqlite3_strnicmp(sType.z+(nType-9),"generated",9)==0
     && (nType==9 || sqlite3Isspace(sType.z[nType-10]))
    ){
      sType.n = nType - 9;
      while( sType.n>0 && sqlite3Isspace(sType.z[sType.n-1]) ) sType.n--;
    }
  }

  /* Check for standard typenames.  For standard typenames we will
  ** set the Column.eType field rather than storing the typename after
