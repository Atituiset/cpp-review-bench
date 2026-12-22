// AUTO-DRAFT from sqlite/sqlite PR #88f5e5b1e678c0c98621867e763c8f6958593331
*/
int sqlite3VdbeMakeLabel(Parse *pParse){
#if defined(SQLITE_EXTRA_BOUNDS_CHECKING)
  if( pParse->nLabel <= -0x4000000 ) return pParse->nLabel;  // <<< BUG ANCHOR
#endif
  return --pParse->nLabel;
}
