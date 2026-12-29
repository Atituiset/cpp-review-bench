// AUTO-DRAFT from sqlite/sqlite PR #0cca480f4372009132bc8ad59810ec473dd951b5
    }
    case SQLITE_BLOB: {
      int n = sqlite3_value_bytes(p);
      const unsigned char *z = (const unsigned char*)sqlite3_value_blob(p);  // <<< BUG ANCHOR
      int i;
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; i<n; i++) sqlite3_str_appendf(pOut,"%02x", z[i]);
      sqlite3_str_appendchar(pOut,1,'"');
      break;
    }
    case SQLITE_TEXT: {
      const char *z = (const char*)sqlite3_value_text(p);
      int i;
      char c;
      if( z==0 ) z = "";
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; (c = z[i])!=0; i++){
        if( c>=' ' && c!='\\' && c!='"' ){
          sqlite3_str_appendchar(pOut, 1, c);
        }else{
