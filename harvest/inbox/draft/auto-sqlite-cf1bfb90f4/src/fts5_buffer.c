// AUTO-DRAFT from sqlite/sqlite PR #152da2a6123ffc311ffdf24a843fe0f3360a43c0
  // <<< BUG ANCHOR
#include "fts5Int.h"

int sqlite3Fts5BufferSize(int *pRc, Fts5Buffer *pBuf, u32 nByte){
  if( (u32)pBuf->nSpace<nByte ){
    u64 nNew = pBuf->nSpace ? pBuf->nSpace : 64;
    u8 *pNew;
    while( nNew<nByte ){
