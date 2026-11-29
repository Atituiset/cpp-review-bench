// AUTO-DRAFT from sqlite/sqlite PR #3546c3916c04352ee44d1288bdc1cc7c6940e19f
#define FTS5_DEFAULT_CRISISMERGE   16
#define FTS5_DEFAULT_HASHSIZE    (1024*1024)
/* …（同文件无关代码省略）… */
#define FTS5_DEFAULT_DELETE_AUTOMERGE 10      /* default 10% */
/* …（同文件无关代码省略）… */
    if( bVal<0 ){
      bBadkey = 1;
    }else{
      pConfig->bPrefixInsttoken = (bVal ? 1 : 0);  // <<< BUG ANCHOR
    }

  }else{
/* …（同文件无关代码省略）… */
  pConfig->nCrisisMerge = FTS5_DEFAULT_CRISISMERGE;
  pConfig->nHashSize = FTS5_DEFAULT_HASHSIZE;
  pConfig->nDeleteMerge = FTS5_DEFAULT_DELETE_AUTOMERGE;

  zSql = sqlite3Fts5Mprintf(&rc, zSelect, pConfig->zDb, pConfig->zName);
  if( zSql ){
