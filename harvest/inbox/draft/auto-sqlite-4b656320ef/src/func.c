// AUTO-DRAFT from sqlite/sqlite PR #60a897a536a8189ee3519eb9fe0e2bba51437d02
  */
  if( r<-4503599627370496.0 || r>+4503599627370496.0 ){
    /* The value has no fractional part so there is nothing to round */
  }else{
    zBuf = sqlite3_mprintf("%#!.*f",(int)n,r);
    if( zBuf==0 ){
