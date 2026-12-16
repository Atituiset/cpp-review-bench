// AUTO-DRAFT from sqlite/sqlite PR #b0bd9841a570a7548fe027cecb06ade67664dafd
    */
    const unsigned char *zEsc = sqlite3_value_text(argv[2]);
    if( zEsc==0 ) return;
    if( sqlite3Utf8CharLen((char*)zEsc, -1)!=1 ){  // <<< BUG ANCHOR
      sqlite3_result_error(context,
          "ESCAPE expression must be a single character", -1);
      return;
