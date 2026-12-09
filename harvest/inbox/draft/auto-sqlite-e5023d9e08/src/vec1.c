// AUTO-DRAFT from sqlite/sqlite PR #3e11a820fd5e545f1b5f7eb7ea0fee9853034dbd
typedef unsigned int   u32;
/* …（同文件无关代码省略）… */
typedef struct Vec1JobQueue Vec1JobQueue;
/* …（同文件无关代码省略）… */
  return rcin;
}  // <<< BUG ANCHOR
static void vec1JobQueueFree(Vec1JobQueue *pQueue){}
static Vec1JobQueue *vec1JobQueueNew(int a){ return 0; }
static int vec1JobQueueAddJob(
  Vec1JobQueue *pQueue,
  void (*xWork)(void *pCtx),
  int (*xFinish)(void *pCtx, int),
  void *pCtx
){
  xWork(pCtx);
  return xFinish ? xFinish(pCtx, SQLITE_OK) : SQLITE_OK;
}
/* …（同文件无关代码省略）… */
  float *aOut,                    /* Array to populate with centroids */
  u32 *aHist                      /* Array to populate with histogram */
){
  const int nJob = (pQueue ? pQueue->nWorker + 1 : 1);
  const int nElem = pVec->nElem;
  const int nVByte = nElem * sizeof_f32;
