// AUTO-DRAFT from sqlite/sqlite PR #38a4bb5154b285784ee6ed0813ac351e8c1d0b98
typedef struct DateTime DateTime;
/* …（同文件无关代码省略）… */
static void computeYMD(DateTime *p){
  int Z, alpha, A, B, C, D, E, X1;
  if( p->validYMD ) return;
  if( !p->validJD ){
    p->Y = 2000;
    p->M = 1;
