// AUTO-DRAFT from sqlite/sqlite PR #703c820a7b887a1adf2a224b8475cab5400576ec
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>

  assert( IsVirtual(pTab) );
  azArg = (const char *const*)pTab->u.vtab.azArg;

  /* Check that the virtual-table is not already being initialized */
  for(pCtx=db->pVtabCtx; pCtx; pCtx=pCtx->pPrior){
    if( pCtx->pTab==pTab ){
