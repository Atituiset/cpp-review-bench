// AUTO-DRAFT from sqlite/sqlite PR #d95803c19c86b05661c747bf07a7d07adc0c6297
typedef struct JsonString JsonString;
/* …（同文件无关代码省略）… */
static int jsonStringGrow(JsonString *p, u32 N){
  u64 nTotal = N<p->nAlloc ? p->nAlloc*2 : p->nAlloc+N+10;
  char *zNew;
  if( p->bStatic ){
    if( p->eErr ) return 1;
    zNew = sqlite3RCStrNew(nTotal);
