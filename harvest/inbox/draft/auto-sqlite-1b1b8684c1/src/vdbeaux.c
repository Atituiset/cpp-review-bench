// AUTO-DRAFT from sqlite/sqlite PR #7b6da2b6c0e2312a37472fdc648a27ccc6849865
*/
int sqlite3VdbeMakeLabel(Parse *pParse){
#if defined(SQLITE_EXTRA_BOUNDS_CHECKING)
  /* This probably unreachable, even with enlarged limits, but that is
  ** difficult for static analyzers (or humans) to prove that without
  ** this branch.  There is measure performance impact by incorporating
  ** this boundary check, however, so it is off by default. */
  if( pParse->nLabel <= -0x40000000 ){
    sqlite3ErrorMsg(pParse, "too many labels");
    return pParse->nLabel;
