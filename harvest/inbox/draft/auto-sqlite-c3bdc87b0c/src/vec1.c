// AUTO-DRAFT from sqlite/sqlite PR #428511752d847117e03b3105075330d95a39d8fb
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <assert.h>
#include <string.h>
#include <time.h>
  // <<< BUG ANCHOR
#define VEC1_DISTANCE_COS  2
/* …（同文件无关代码省略）… */
#define VEC1_HEADER_VERSION     (0*1000 + 4)
#define VEC1_HEADER_VERSION_BIN (0*1000 + 7)
/* …（同文件无关代码省略）… */
#define VEC1_CURRENT_FMTVERSION (0*1000 + 4)
/* …（同文件无关代码省略）… */
# define INFINITY HUGE_VAL
/* …（同文件无关代码省略）… */
typedef sqlite3_int64  i64;
typedef sqlite3_uint64 u64;
typedef unsigned char   u8;
typedef unsigned int   u32;
/* …（同文件无关代码省略）… */
#define VERTICAL_SUM_GENERIC(aAcc, nAcc, I) {                                 \
  int dd;                                                                     \
  for(dd=4; dd<nAcc; dd++) aAcc[dd & 3] = I (aAcc[dd & 3], aAcc[dd]);         \
  for(dd=2; dd<4 && dd<nAcc; dd++) aAcc[dd & 1] = I (aAcc[dd & 1], aAcc[dd]); \
  if( nAcc>1 ) aAcc[0] = I (aAcc[0], aAcc[1]);                                \
}
/* …（同文件无关代码省略）… */
# define VEC1_HAVE_AVX2 1
/* …（同文件无关代码省略）… */
# define VEC1_TRANSPOSE_WIDTH 32
/* …（同文件无关代码省略）… */
#  define FMADD(a,b,c) _mm256_fmadd_ps((a),(b),(c))
/* …（同文件无关代码省略）… */
# define LOADU(a) _mm256_loadu_ps(a)
/* …（同文件无关代码省略）… */
# define HORIZONTAL_SUM(s, vec) \
    {                                                    \
      __m128 vc_high = _mm256_extractf128_ps(vec, 1);    \
      __m128 vc_low = _mm256_castps256_ps128(vec);       \
      __m128 vc128 = _mm_add_ps(vc_high, vc_low);        \
      vc128 = _mm_hadd_ps(vc128, vc128);                 \
      vc128 = _mm_hadd_ps(vc128, vc128);                 \
      s = _mm_cvtss_f32(vc128);                          \
    }
/* …（同文件无关代码省略）… */
# define VERTICAL_SUM(aAcc, nAcc) VERTICAL_SUM_GENERIC(aAcc,nAcc,_mm256_add_ps)
/* …（同文件无关代码省略）… */
# define VEC1_HAVE_NEON 1
/* …（同文件无关代码省略）… */
#define size_of_array(X) ((int)(sizeof(X)/sizeof((X)[0])))
#define MAX(a,b) ((a<b) ? (b) : (a))
#define MIN(a,b) ((a>b) ? (b) : (a))
/* …（同文件无关代码省略）… */
#define UNUSED_PARAMETER(x)    (void)(x)
#define UNUSED_PARAMETER2(x,y) (void)(x),(void)(y)
/* …（同文件无关代码省略）… */
typedef struct Vec1Tab Vec1Tab;
/* …（同文件无关代码省略）… */
#define VEC1_HEADER_SIZE (6*sizeof_u32)
/* …（同文件无关代码省略）… */
#define VEC1_MODEL_INDEX    0x01
#define VEC1_MODEL_ROTATE   0x02
#define VEC1_MODEL_RESIDUAL 0x04
#define VEC1_MODEL_BITQUANT 0x08
#define VEC1_MODEL_WHT      0x10
/* …（同文件无关代码省略）… */
#define sizeof_u32 4
/* …（同文件无关代码省略）… */
#define sizeof_f64 8
/* …（同文件无关代码省略）… */
static int vec1CorruptError(void){
  return SQLITE_CORRUPT_VTAB;
}
#define VEC1_CORRUPT vec1CorruptError();
/* …（同文件无关代码省略）… */
static void vec1PutU32(u8 *aBuf, u32 val){
  aBuf[0] = (val >> 24) & 0xFF;
  aBuf[1] = (val >> 16) & 0xFF;
  aBuf[2] = (val >>  8) & 0xFF;
  aBuf[3] = (val >>  0) & 0xFF;
}
/* …（同文件无关代码省略）… */
static u32 vec1GetU32(const u8 *aBuf){
  return (((u32)aBuf[0]) << 24)
       + (((u32)aBuf[1]) << 16)
       + (((u32)aBuf[2]) <<  8)
       + (((u32)aBuf[3]) <<  0);
}
/* …（同文件无关代码省略）… */
static void vec1HeaderRead(const u8 *aBuf, Vec1ModelHeader *p){
  p->iVersion = vec1GetU32(&aBuf[0]);
  p->flags = vec1GetU32(&aBuf[4]);
  p->nElem = vec1GetU32(&aBuf[8]);
  p->nCodebook = vec1GetU32(&aBuf[12]);
  p->nBucket = vec1GetU32(&aBuf[16]);
  p->eDistance = vec1GetU32(&aBuf[20]);
}
/* …（同文件无关代码省略）… */
typedef struct Vec1Buffer Vec1Buffer;
/* …（同文件无关代码省略）… */
static float vec1DotProduct(
  int d,
  const float *A,
  const float *B
){
  float sum = 0.0f;
  int j = 0;

#ifdef VEC1_HAVE_AVX2
# ifndef VEC1_DOT_NACC
#  define VEC1_DOT_NACC 4
# endif
  const int nAcc = VEC1_DOT_NACC;
  int cc;

  /* Create and initialize to zero nAcc accumulator registers. */
  __m256 acc[VEC1_DOT_NACC];
  for(cc=0; cc<nAcc; cc++) acc[cc] = _mm256_setzero_ps();

  for(; j<=(d-(8*nAcc)); j+=(8*nAcc)){
    for(cc=0; cc<nAcc; cc++){
      acc[cc] = FMADD(LOADU(&A[j+cc*8]), LOADU(&B[j+cc*8]), acc[cc]);
    }
  }

  /* Sum all nAcc accumulators into acc[0]. */
  VERTICAL_SUM(acc, nAcc);

  /* Process the part of the tail that can be done 8 elements at a time
  ** using acc[0] as the accumulator. Then sum all 8 elements of acc[0]
  ** into scalar float "sum".  */
  for(; j<=(d-8); j+=8){
    acc[0] = FMADD(LOADU(&A[j]), LOADU(&B[j]), acc[0]);
  }
  HORIZONTAL_SUM(sum, acc[0]);
#endif
#ifdef VEC1_HAVE_NEON
# ifndef VEC1_DOT_NACC
#  define VEC1_DOT_NACC 8
# endif
  const int nAcc = VEC1_DOT_NACC;
  int cc;

  /* Create and initialize to zero nAcc accumulator registers. */
  float32x4_t acc[VEC1_DOT_NACC];
  for(cc=0; cc<nAcc; cc++) acc[cc] = vdupq_n_f32(0.0f);

  for(; j<=(d-(4*nAcc)); j+=(4*nAcc)){
    for(cc=0; cc<nAcc; cc++){
      float32x4_t a = vld1q_f32(&A[j+cc*4]);
      float32x4_t b = vld1q_f32(&B[j+cc*4]);
      acc[cc] = vfmaq_f32(acc[cc], a, b);
    }
  }

  /* Sum all nAcc accumulators into acc[0]. */
  VERTICAL_SUM(acc, nAcc);

  /* Process the part of the tail that can be done 4 elements at a time
  ** using acc[0] as the accumulator. Then sum all 4 elements of acc[0]
  ** into scalar float "sum".  */
  for(; j<=(d-4); j+=4){
    acc[0] = vfmaq_f32(acc[0], vld1q_f32(&A[j]), vld1q_f32(&B[j]));
  }
  sum = vaddvq_f32(acc[0]);
#endif

  for(; j<d; j++){
    sum += A[j] * B[j];
  }

  return sum;
}
/* …（同文件无关代码省略）… */
static void vec1RotateVector(
  int d,
  const float* A,                 /* d x d, row-major */
  const float* x,                 /* input vector, length d */
  float* y                        /* output vector, length d */
){
  int i;
  for(i=0; i<d; i++){
    y[i] = vec1DotProduct(d, &A[i*d], x);
  }
}
/* …（同文件无关代码省略）… */
static void vec1NormalizeVector(float *aElem, int nElem){
  int ii;
  double fSum = vec1DotProduct(nElem, aElem, aElem);
  if( fSum==0.0 ) return;
  fSum = 1.0 / sqrt(fSum);
  for(ii=0; ii<nElem; ii++){
    aElem[ii] = (float)(aElem[ii] * fSum);
  }
}
/* …（同文件无关代码省略）… */
static int vec1BufferGrow(Vec1Buffer *pBuf, sqlite3_int64 nByte){
  if( nByte>pBuf->nAlloc-pBuf->n ){
    sqlite3_int64 nNew = pBuf->nAlloc;
    unsigned char *aNew = 0;

    if( nNew==0 ) nNew = nByte + 100;
    while( nNew < (pBuf->n + nByte) ){
      nNew = nNew * 2;
    }
    aNew = sqlite3_realloc64(pBuf->a, nNew);
    if( aNew==0 ){
      return SQLITE_NOMEM;
    }
    pBuf->a = aNew;
    pBuf->nAlloc = (int)nNew;
  }

  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static int vec1BufferSize(Vec1Buffer *pBuf, sqlite3_int64 nByte){
  if( nByte>pBuf->nAlloc ){
    u8 *aNew = sqlite3_realloc64(pBuf->a, nByte);
    if( aNew==0 ){
      return SQLITE_NOMEM;
    }
    pBuf->a = aNew;
    pBuf->nAlloc = (int)nByte;
  }
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static void vec1BufferFree(Vec1Buffer *pBuf){
  sqlite3_free(pBuf->a);
  memset(pBuf, 0, sizeof(Vec1Buffer));
}
/* …（同文件无关代码省略）… */
static u64 vec1GetU64(const u8 *aBuf){
  return (((u64)aBuf[0]) << 56)
       + (((u64)aBuf[1]) << 48)
       + (((u64)aBuf[2]) << 40)
       + (((u64)aBuf[3]) << 32) 
       + (((u64)aBuf[4]) << 24)
       + (((u64)aBuf[5]) << 16)
       + (((u64)aBuf[6]) <<  8)
       + (((u64)aBuf[7]) <<  0);
}
/* …（同文件无关代码省略）… */
static void vec1Sub(float *aOut, const float *a1, const float *a2, int n){
  int i;
  for(i=0; i<n; i++){
    aOut[i] = a1[i] - a2[i];
  }
}
/* …（同文件无关代码省略）… */
static double vec1L2Dist(
  const float *a1,
  const float *a2,
  int n
){
  double ret = 0.0f;
  int i = 0;

#ifdef VEC1_HAVE_AVX2
# ifndef VEC1_L2_NACC 
#  define VEC1_L2_NACC 4
# endif
  const int nAcc = VEC1_L2_NACC;
  int c;

  /* Create and initialize to zero nAcc accumulator registers. */
  __m256 acc[VEC1_L2_NACC];
  for(c=0; c<nAcc; c++) acc[c] = _mm256_setzero_ps();

  for(; i<=(n-(8*nAcc)); i+=(8*nAcc)){
    __m256 d[VEC1_L2_NACC];
    for(c=0; c<nAcc; c++){
      d[c] = _mm256_sub_ps(LOADU(&a1[i+c*8]), LOADU(&a2[i+c*8]));
      acc[c] = FMADD(d[c], d[c], acc[c]);
    }
  }

  /* Sum all nAcc accumulators into acc[0]. */
  VERTICAL_SUM(acc, nAcc);

  /* Process the part of the tail that can be done 8 elements at a time
  ** using acc[0] as the accumulator. Then sum all 8 elements of acc[0] 
  ** into scalar float "ret".  */
  for(; i<=(n-8); i+=8){
    __m256 d = _mm256_sub_ps(LOADU(&a1[i]), LOADU(&a2[i]));
    acc[0] = FMADD(d, d, acc[0]);
  }
  HORIZONTAL_SUM(ret, acc[0]);
#endif /* VEC1_HAVE_AVX2 */

#ifdef VEC1_HAVE_NEON
# ifndef VEC1_L2_NACC 
#  define VEC1_L2_NACC 8
# endif
  const int nAcc = VEC1_L2_NACC;
  int c, s;

  /* Create and initialize to zero nAcc accumulator registers. */
  float32x4_t acc[VEC1_L2_NACC];
  for(c=0; c<nAcc; c++) acc[c] = vdupq_n_f32(0.0f);

  for(; i<=(n-(4*nAcc)); i+=(4*nAcc)){
    float32x4_t d[VEC1_L2_NACC];
    for(c=0; c<nAcc; c++){
      d[c] = vsubq_f32(vld1q_f32(&a1[i+c*4]), vld1q_f32(&a2[i+c*4]));
      acc[c] = vmlaq_f32(acc[c], d[c], d[c]);
    }
  }

  /* Sum all nAcc accumulators into acc[0]. */
  VERTICAL_SUM(acc, nAcc);

  for(; i<=(n-4); i+=4){
    float32x4_t d = vsubq_f32(vld1q_f32(&a1[i]), vld1q_f32(&a2[i]));
    acc[0] = vmlaq_f32(acc[0], d, d);
  }
  ret = vaddvq_f32(acc[0]);
#endif /* VEC1_HAVE_NEON */

  for(; i<n; i++){
    double diff = a1[i] - a2[i];
    ret += (diff * diff);
  }

  return ret;
}
/* …（同文件无关代码省略）… */
static double vec1VectorNorm2(const float *a1, int n){
  return vec1DotProduct(n, a1, a1);
}
/* …（同文件无关代码省略）… */
static void *vec1MallocZero(i64 nByte){
  void *pRet = sqlite3_malloc64(nByte);
  if( pRet ){
    memset(pRet, 0, nByte);
  }
  return pRet;
}
/* …（同文件无关代码省略）… */
#define VEC1_BLOCKSIZE_MIN 1024
#define VEC1_BLOCKSIZE_MAX (16*1024*1024)
/* …（同文件无关代码省略）… */
#define VEC1_BLOCKSIZE_DEFAULT         (1024*1024)
#define VEC1_BLOCKSIZE_MIN_DEFAULT     (16*1024)
/* …（同文件无关代码省略）… */
#define VEC1_VECSIZE_MIN      2
#define VEC1_VECSIZE_MAX   4096
/* …（同文件无关代码省略）… */
#define VEC1_PQ_CODEBOOK_SZ 256
/* …（同文件无关代码省略）… */
static int vec1BestMatchSimple(
  const float *aCodebook,         /* Codebook of nCodeElem element vectors */
  int nCode,                      /* Number of vectors in aCodebook */
  const float *aSub,              /* nCodeElem element vector */
  int nCodeElem,                  /* Size of vectors in elements */
  double *pfBest                  /* Distance to best match */
){
  double fBestDist = INFINITY;
  int iBest = 0;
  int ii;

  for(ii=0; ii<nCode; ii++){
    double fDist = vec1L2Dist(aSub, &aCodebook[ii*nCodeElem], nCodeElem);
    if( fDist<fBestDist ){
      iBest = ii;
      fBestDist = fDist;
    }
  }
  assert( iBest>=0 && iBest<nCode );

  if( pfBest ) *pfBest += fBestDist;
  return iBest;
}
/* …（同文件无关代码省略）… */
#define VEC1_BUCKET_TOLERANCE 0.00001
/* …（同文件无关代码省略）… */
static int vec1BucketIsNearTie(double fBest, double fDist){
  return (fDist - fBest) <= (fBest * VEC1_BUCKET_TOLERANCE);
}
/* …（同文件无关代码省略）… */
static void vec1CodebookTranspose(
  const float *aIn,               /* Centroid array in on-disk format */
  int nElem,                      /* Number of elements in each vectors */
  int nWidth,                     /* Transpose width */
  int nK,                         /* Number of centroids */
  float *aOut                     /* Populate this array with transformation */
){
  int K, d;
  float *pOut = aOut;

  /* If nK is not divisible by nWidth, just ignore any tail vectors. */
  assert( (nK % nWidth)==0 || nWidth==VEC1_MULTIMATCH_NCENT );
  nK = (nK / nWidth) * nWidth;

  for(K=0; K<nK; K+=nWidth){
    for(d=0; d<nElem; d++){
      int ii;
      for(ii=0; ii<nWidth; ii++){
        (*pOut++) = aIn[ (K+ii)*nElem + d ];
      }
    }
  }
  assert( pOut==&aOut[ nElem * nK ] );
}
/* …（同文件无关代码省略）… */
static int vec1IsPow2(int n) { 
  return n > 0 && (n & (n-1)) == 0; 
}
/* …（同文件无关代码省略）… */
static void vec1WHT(float *x, int n){
  const float fScale = (float)(1.0 / sqrt((double)n));
  int stride, i, j;
  assert( vec1IsPow2(n) );
  for (stride = 1; stride < n; stride <<= 1) {
    for (i = 0; i < n; i += stride << 1) {
      for (j = i; j < i + stride; j++) {
        float a = x[j];
        float b = x[j + stride];
        x[j]        = a + b;
        x[j+stride] = a - b;
      }
    }
  }
  for(i=0; i<n; i++) x[i] *= fScale;
}
/* …（同文件无关代码省略）… */
static void vec1ApplyWHT(float *aVec, int nElem){
  if (vec1IsPow2(nElem)) {
    vec1WHT(aVec, nElem);
  }else{
    int p = 1;
    while( (p<<1)<nElem ) p = p<<1;
    vec1WHT(aVec, p);
    vec1WHT(aVec + nElem - p, p);
  }
}
/* …（同文件无关代码省略）… */
typedef struct Vec1Model Vec1Model;
/* …（同文件无关代码省略）… */
static int vec1ModelIsCorrupt(Vec1Model *pMod){
  u32 f = pMod->hdr.flags;
  
  if( pMod->hdr.nElem>VEC1_VECSIZE_MAX ) return 1;
  if( pMod->hdr.nBucket>VEC1_MAX_BUCKET ) return 1;
  if( pMod->hdr.nCodebook>pMod->hdr.nElem ) return 1;
  if( (f & VEC1_MODEL_RESIDUAL) && pMod->hdr.nBucket==0 ) return 1;
  if( (f & VEC1_MODEL_ROTATE) && (f & VEC1_MODEL_WHT) ) return 1;
  if( pMod->hdr.nElem==0 && pMod->hdr.nBucket>0 ) return 1;

  return 0;
}
/* …（同文件无关代码省略）… */
static int vec1DecodeModel(
  const u8 *aBlob,
  int nByte,
  Vec1Model *pMod,
  char **pzErr
){
  const u8 *pCsr = aBlob;
  int nCodebook = 0;

  if( nByte<VEC1_HEADER_SIZE ){
    *pzErr = sqlite3_mprintf("vec1: model too small - %d bytes", nByte);
    return SQLITE_ERROR;
  }
  vec1HeaderRead(aBlob, &pMod->hdr);
  pCsr += VEC1_HEADER_SIZE;

  assert( VEC1_HEADER_VERSION_BIN>VEC1_HEADER_VERSION );
  if( pMod->hdr.iVersion!=VEC1_HEADER_VERSION 
   && pMod->hdr.iVersion!=VEC1_HEADER_VERSION_BIN
  ){
    if( pMod->hdr.iVersion<VEC1_HEADER_VERSION_BIN ){
      *pzErr = sqlite3_mprintf("vec1: unrecognized model version");
    }else{
      *pzErr = sqlite3_mprintf(
          "vec1: unsupported model version - require vec1 %d.%d",
          (pMod->hdr.iVersion / 1000), (pMod->hdr.iVersion % 1000)
      );
    }
    return SQLITE_ERROR;
  }

  /* Check various header fields are within the acceptable ranges. This also
  ** serves to ensure that the 32-bit arithmetic used to calculate offsets
  ** below does not overflow.  */
  if( vec1ModelIsCorrupt(pMod) ){
    *pzErr = sqlite3_mprintf("vec1: model is corrupt");
    return SQLITE_ERROR;
  }

  nCodebook = pMod->hdr.nCodebook;
  if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ){
    /* A binary quantizer uses either 1 bit for each element (nCodeElem==8)
    ** or 1 bit for each pair of elements (nCodeElem==16) of the vector.
    ** The code that encodes and compares vectors relies on nCodeElem being
    ** one of these two values, so a model with any other nCodebook value,
    ** including 0, is corrupt.  */
    if( nCodebook>0 && ((pMod->hdr.nElem + 7)/8)==(u32)nCodebook ){
      pMod->nCodeElem = 8;
    }else if( nCodebook>0 && ((pMod->hdr.nElem + 15)/16)==(u32)nCodebook ){
      pMod->nCodeElem = 16;
    }else{
      *pzErr = sqlite3_mprintf("vec1: unrecognized bq codesize");
      return SQLITE_ERROR;
    }
  }else if( nCodebook>0 ){
    pMod->nCodeElem = (pMod->hdr.nElem + nCodebook-1)/nCodebook;

    /* Each codebook must cover at least one element of the vector. A
    ** model produced by training always has nCodebook set to the minimum
    ** number of nCodeElem sized sub-vectors required to cover the vector. */
    if( (u32)(nCodebook-1)*pMod->nCodeElem>=pMod->hdr.nElem ){
      *pzErr = sqlite3_mprintf("vec1: model is corrupt");
      return SQLITE_ERROR;
    }
    pMod->aModel = (float*)pCsr;
    pCsr += (nCodebook*pMod->nCodeElem*VEC1_PQ_CODEBOOK_SZ * sizeof_f32);
  }
  if( pMod->hdr.nBucket>0 ){
    pMod->aCentroid = (float*)pCsr;
    pCsr += (pMod->hdr.nElem * pMod->hdr.nBucket * sizeof_f32);
  }
  if( (pMod->hdr.flags & VEC1_MODEL_ROTATE) ){
    pMod->aRotation = (float*)pCsr;
    pCsr += (pMod->hdr.nElem * pMod->hdr.nElem * sizeof_f32);
  }

  if( (pCsr - aBlob)!=nByte ){
    *pzErr = sqlite3_mprintf(
        "vec1: model size mismatch: have %d, expected %d", nByte, (pCsr-aBlob)
    );
    return SQLITE_ERROR;
  }

  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
# define vec1ModelFreeTCent(pMod)
/* …（同文件无关代码省略）… */
#define VEC1_META_GENERIC         0x01
#define VEC1_META_1BYTEINT        0x02
#define VEC1_META_4BYTEINT        0x04
#define VEC1_META_REAL            0x08
/* …（同文件无关代码省略）… */
#define VEC1_META_TYPEMASK ( \
  VEC1_META_GENERIC | VEC1_META_1BYTEINT | VEC1_META_4BYTEINT | VEC1_META_REAL \
)
/* …（同文件无关代码省略）… */
#define VEC1_META_SZHDR 8
#define VEC1_META_1BYTENULL 255
/* …（同文件无关代码省略）… */
#define VEC1_META_REALNULL  0x7FF8000000000001
/* …（同文件无关代码省略）… */
#define VEC1_META_4BYTENULL  +2147483647
/* …（同文件无关代码省略）… */
#define VEC1_META_PADDING 20
/* …（同文件无关代码省略）… */
#define VEC1_LIST_64BIT   0x01    /* Set for 64-bit rowids, clear for 32-bit */
#define VEC1_LIST_SORTED  0x02    /* True if rowid array is in sorted order */
/* …（同文件无关代码省略）… */
#define VEC1_LIST_SZHDR (3*sizeof_u32)
/* …（同文件无关代码省略）… */
#define VEC1_TOMBSTONE_32    0xFFFFFFFF
#define VEC1_TOMBSTONE_64             0
/* …（同文件无关代码省略）… */
#define VEC1_CONFIG_MODEL         0
#define VEC1_CONFIG_BLOCKSIZE     1
#define VEC1_CONFIG_NELEM         2
#define VEC1_CONFIG_BLOCKSIZE_MIN 3
#define VEC1_CONFIG_FMTVERSION    5
/* …（同文件无关代码省略）… */
#define VEC1_PQ_BLOCKSIZE 16
/* …（同文件无关代码省略）… */
typedef struct Vec1ListBuilder Vec1ListBuilder;
/* …（同文件无关代码省略）… */
typedef struct Vec1Writer Vec1Writer;
/* …（同文件无关代码省略）… */
#define VEC1_META_COLUMN_BITS 8
#define VEC1_MAX_META_COLUMNS (1<<VEC1_META_COLUMN_BITS)
/* …（同文件无关代码省略）… */
typedef struct Vec1MetaValue Vec1MetaValue;
/* …（同文件无关代码省略）… */
static char *vec1MPrintf(int *pRc, const char *zFmt, ...){
  char *zRet = 0;
  va_list ap;
  va_start(ap, zFmt);
  zRet = sqlite3_vmprintf(zFmt, ap);
  va_end(ap);

  if( *pRc==SQLITE_OK ){
    if( zRet==0 ){
      *pRc = SQLITE_NOMEM;
    }
  }else{
    sqlite3_free(zRet);
    zRet = 0;
  }

  return zRet;
}
/* …（同文件无关代码省略）… */
static void vec1VtabError(Vec1Tab *pTab, const char *zFmt, ...){
  char *zMsg = 0;
  va_list ap;
  va_start(ap, zFmt);
  zMsg = sqlite3_vmprintf(zFmt, ap);
  va_end(ap);
  sqlite3_free(pTab->base.zErrMsg);
  pTab->base.zErrMsg = zMsg;
}
/* …（同文件无关代码省略）… */
static int vec1PrepareSql(
  Vec1Tab *pTab, 
  sqlite3_stmt **ppStmt,
  const char *zFmt, 
  ...
){
  char *zSql = 0;
  int rc = SQLITE_OK;
  va_list ap;

  va_start(ap, zFmt);
  zSql = sqlite3_vmprintf(zFmt, ap);
  va_end(ap);

  *ppStmt = 0;
  if( zSql ){
    rc = sqlite3_prepare_v2(pTab->db, zSql, -1, ppStmt, 0);
    sqlite3_free(zSql);
    if( rc!=SQLITE_OK ){
      vec1VtabError(pTab, "%s", sqlite3_errmsg(pTab->db));
    }
  }else{
    rc = SQLITE_NOMEM;
  }
  return rc;
}
/* …（同文件无关代码省略）… */
#define VEC1_SQL_INSERT_IDX    2
/* …（同文件无关代码省略）… */
#define VEC1_SQL_SCAN_IDX      3
/* …（同文件无关代码省略）… */
#define VEC1_SQL_LOAD_CONFIG   7
/* …（同文件无关代码省略）… */
static int vec1GetSql(Vec1Tab *pTab, int eSql, sqlite3_stmt **ppStmt){
  const char *azSql[] = {
#define VEC1_SQL_INSERT_BASE   0
    "INSERT INTO %Q.'%q_base' VALUES(?, ?%s)",
    "SELECT * FROM %Q.'%q_base' ORDER BY 1",
    "INSERT INTO %Q.'%q_idx'(id, bucket, first, last, val)VALUES(?,?,?,?,?)",

    "SELECT val, bucket, rowid FROM %Q.'%q_idx'",
    "SELECT sum( length(val) / ? ) FROM %Q.'%q_idx'",

    "REPLACE INTO %Q.'%q_config'(id, val) VALUES(?, ?)",
    "INSERT INTO %Q.'%q_config'(id, val) VALUES(?, 1) "
      "ON CONFLICT(id) DO UPDATE SET val=val+1",

    "SELECT id, val FROM %Q.'%q_config'",

#define VEC1_SQL_LOOKUP_BASE   8
    "SELECT * FROM %Q.'%q_base' WHERE id=?",

#define VEC1_SQL_EDIT_IDX      9
    "SELECT id, min( length(val) ) FROM %Q.'%q_idx' WHERE bucket=?",

#define VEC1_SQL_DEL_LOOKUP_BASE 10
    /* Used when removing a row by id. This statement deletes the %_base
    ** entry and returns the vector so that the user may use it to 
    ** find the %_idx entry to delete.  */
    "DELETE FROM %Q.'%q_base' WHERE id=? RETURNING vector",

#define VEC1_SQL_SEARCH_IDX 11
    "SELECT id FROM %Q.'%q_idx' WHERE bucket=? AND ? BETWEEN first AND last",

#define VEC1_SQL_SEARCH_IDX_FOR_INSERT 12
    "SELECT id, first, last, val "
      "FROM %Q.'%q_idx' WHERE bucket=? AND length(val)<? LIMIT 1",

#define VEC1_SCAN_BUCKET 13
    "SELECT val, bucket, rowid FROM %Q.'%q_idx' WHERE bucket = 0+?",

#define VEC1_SQL_UPDATE_BASE   14
    "UPDATE %Q.'%q_base' SET vector = ? WHERE id=?",

#define VEC1_SQL_DELETE_FROM_IDX 15
    "DELETE FROM %Q.'%q_idx' WHERE id = ?",

#define VEC1_SQL_UPDATE_BASE2   16
    "UPDATE %Q.'%q_base' SET vector = ?, id=id WHERE id=?",

#define VEC1_SQL_READ_META   17
    "SELECT val FROM %Q.'%q_meta' WHERE id=?",

#define VEC1_SQL_WRITE_META   18
    "REPLACE INTO %Q.'%q_meta' VALUES(?, ?)",

#define VEC1_SQL_DELETE_FROM_META 19
    "DELETE FROM %Q.'%q_meta' WHERE id BETWEEN (?1<<8) AND (?1<<8)+255",
  };
  int rc = SQLITE_OK;

  assert( eSql>=0 && eSql<size_of_array(azSql) );
  assert( size_of_array(azSql)==size_of_array(pTab->aStmt) );

  if( pTab->aStmt[eSql]==0 ){

    if( eSql==VEC1_SQL_INSERT_BASE ){
      int ii;
      char *zExtra = 0;
      for(ii=0; ii<pTab->nMeta; ii++){
        zExtra = vec1MPrintf(&rc, "%z,?", zExtra);
      }
      if( rc==SQLITE_OK ){
        rc = vec1PrepareSql(
            pTab, &pTab->aStmt[eSql], azSql[eSql], 
            pTab->zDb, pTab->zName, zExtra
        );
      }
      sqlite3_free(zExtra);
    }else{
      rc = vec1PrepareSql(
          pTab, &pTab->aStmt[eSql], azSql[eSql], pTab->zDb, pTab->zName
      );
    }
  }

  *ppStmt = pTab->aStmt[eSql];
  return rc;
}
/* …（同文件无关代码省略）… */
static void vec1UnloadModel(Vec1Tab *pTab){
  sqlite3_free(pTab->pModBlob);
  sqlite3_free(pTab->mod.aModelT);
  vec1ModelFreeTCent(&pTab->mod);
  pTab->pModBlob = 0;
  pTab->cfg.iModelVersion = 0;
  memset(&pTab->mod, 0, sizeof(pTab->mod));
}
/* …（同文件无关代码省略）… */
static void vec1UnloadConfig(Vec1Tab *pTab){
  pTab->cfg.nElem = 0;
}
/* …（同文件无关代码省略）… */
static void vec1StmtReset(int *pRc, sqlite3_stmt *pStmt){
  int rc = sqlite3_reset(pStmt);
  if( *pRc==SQLITE_OK ) *pRc = rc;
}
/* …（同文件无关代码省略）… */
static void vec1StmtFinalize(int *pRc, sqlite3_stmt *pStmt){
  int rc = sqlite3_finalize(pStmt);
  if( *pRc==SQLITE_OK ) *pRc = rc;
}
/* …（同文件无关代码省略）… */
static int vec1EncodedVectorSize(const Vec1Model *pMod){
  int ret = (int)pMod->hdr.nCodebook;
  if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ) ret += sizeof_f32;
  return ret;
}
/* …（同文件无关代码省略）… */
static int vec1CheckIdxSize(Vec1Tab *p, const u8 *aBlob, i64 nBlob){
  int bRet = 1;

  /* If the blob is smaller than 12 bytes, it must be corrupt */
  if( nBlob>=VEC1_LIST_SZHDR ){

    /* Read the flags and number-of-entries fields */
    u32 flags = vec1GetU32(&aBlob[0]);
    i64 nEntry = (int)vec1GetU32(&aBlob[4]);
    const i64 szRowid = ((flags & VEC1_LIST_64BIT) ? 8 : 4);

    if( p->mod.hdr.nCodebook>0 ){
      const i64 nBlk = ((nEntry+VEC1_PQ_BLOCKSIZE-1) / VEC1_PQ_BLOCKSIZE);
      const i64 szBlk = VEC1_PQ_BLOCKSIZE * vec1EncodedVectorSize(&p->mod);
      bRet = (nBlob!=(VEC1_LIST_SZHDR + nEntry*szRowid + nBlk*szBlk));
    }else{
      const i64 szVec = p->cfg.nElem*sizeof_f32;
      bRet = (nBlob!=(VEC1_LIST_SZHDR + nEntry*szRowid + nEntry*szVec));
    }
  }
  return bRet;
}
/* …（同文件无关代码省略）… */
static int vec1CheckRecursion(Vec1Tab *pTab){
  if( pTab->bBusy ){
    vec1VtabError(pTab,
        "vec1: unsupported trigger, view or foreign key on shadow table of \"%s\"",
        pTab->zName
    );
    return SQLITE_CORRUPT_VTAB;
  }
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static int vec1ModelTransform(
  Vec1Model *pMod, 
  float **paOut
){
  if( pMod->aModel ){
    const int nCodebook = pMod->hdr.nCodebook;
    const int nCodeElem = pMod->nCodeElem;
    int M;
  
    float *pOut = (float*)sqlite3_malloc(
        sizeof_f32 * nCodebook * nCodeElem * VEC1_PQ_CODEBOOK_SZ
    );
    if( pOut==0 ) return SQLITE_NOMEM;
    *paOut = pOut;
  
    /* For VEC1_TRANSPOSE_WIDTH==8, the order of elements in output is:
    **
    **     aModel[M=0][d=0]            [K=0..7]
    **     aModel[M=0][d=1]            [K=0..7]
    **     aModel[M=0][d=2]            [K=0..7]
    **     ...
    **     aModel[M=0][d=(nCodeElem-1)][K=0..7]
    **     aModel[M=0][d=0]            [K=8..15]
    **     aModel[M=0][d=1]            [K=8..15]
    **     aModel[M=0][d=2]            [K=8..15]
    **     ...
    **     aModel[M=0][d=(nCodeElem-1)][K=248..255]
    **     aModel[M=1][d=0]            [K=0..7]
    **     ...
    */
    for(M=0; M<nCodebook; M++){
      vec1CodebookTranspose(
        &pMod->aModel[ M * nCodeElem * VEC1_PQ_CODEBOOK_SZ ],
        nCodeElem, VEC1_TRANSPOSE_WIDTH, VEC1_PQ_CODEBOOK_SZ,
        &pOut[ M * nCodeElem * VEC1_PQ_CODEBOOK_SZ ]
      );
    }
  }

  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static int vec1LoadModel(Vec1Tab *pTab){
  int rc = SQLITE_OK;

  sqlite3 *db = pTab->db;
  sqlite3_blob *pBlob = 0;

  vec1UnloadModel(pTab);
  rc = sqlite3_blob_open(db, pTab->zDb, pTab->zTrainTbl, "val", 1, 0, &pBlob);
  if( rc==SQLITE_OK ){
    int nByte = sqlite3_blob_bytes(pBlob);
    void *pData = sqlite3_malloc(nByte);
    if( pData==0 ){
      rc = SQLITE_NOMEM;
    }else{
      rc = sqlite3_blob_read(pBlob, pData, nByte, 0);
      pTab->pModBlob = pData;
    }
    if( rc==SQLITE_OK ){
      rc = vec1DecodeModel(pData, nByte, &pTab->mod, &pTab->base.zErrMsg);
    }
    sqlite3_blob_close(pBlob);
  }

  if( rc==SQLITE_OK ){
    rc = vec1ModelTransform(&pTab->mod, &pTab->mod.aModelT);
  }

  if( rc!=SQLITE_OK ){
    vec1UnloadModel(pTab);
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static const float *vec1TransformInputVector(
  const Vec1Model *pMod,
  float *aTmp,
  const float *aInput
){
  const float *aRet = aInput;
  
  if( (pMod->hdr.flags & VEC1_MODEL_ROTATE) ){
    vec1RotateVector(pMod->hdr.nElem, pMod->aRotation, aInput, aTmp);
    if( pMod->hdr.eDistance==VEC1_DISTANCE_COS ){
      vec1NormalizeVector(aTmp, pMod->hdr.nElem);
    }
    aRet = aTmp;
  }else{
    const int nCodebook = pMod->hdr.nCodebook;
    if(
        (pMod->hdr.flags & VEC1_MODEL_WHT)
     || (pMod->hdr.eDistance==VEC1_DISTANCE_COS)
     || (nCodebook>0 && (u32)nCodebook*(u32)pMod->nCodeElem!=pMod->hdr.nElem)
    ){
      memcpy(aTmp, aRet, pMod->hdr.nElem * sizeof_f32);
      /* If distance=cos, normalize the vector before applying the WHT
      ** transform. The WHT does not change the magnitude of the vector, 
      ** so there is no need to normalize it again afterwards.  */
      if( pMod->hdr.eDistance==VEC1_DISTANCE_COS ){
        vec1NormalizeVector(aTmp, pMod->hdr.nElem);
      }
      if( (pMod->hdr.flags & VEC1_MODEL_WHT) ){
        vec1ApplyWHT(aTmp, pMod->hdr.nElem);
      }
      aRet = aTmp;
    }
  }

  return aRet;
}
/* …（同文件无关代码省略）… */
static void vec1ModelTDist(
  const float *pIn,
  const float *aVec,
  int nCodeElem,
  float *aOut
){
  int d;

#if defined(VEC1_HAVE_AVX2)
  __m256 acc[ VEC1_TRANSPOSE_WIDTH / 8 ];
  const int nAcc = (VEC1_TRANSPOSE_WIDTH / 8);
  int c;

  for(c=0; c<nAcc; c++) acc[c] = _mm256_setzero_ps();
  for(d=0; d<nCodeElem; d++){
    __m256 v = _mm256_set1_ps(aVec[d]);
    for(c=0; c<nAcc; c++){
      __m256 diff = _mm256_sub_ps(v, LOADU(&pIn[c*8]));
      acc[c] = FMADD(diff, diff, acc[c]);
    }
    pIn += VEC1_TRANSPOSE_WIDTH;
  }
  for(c=0; c<nAcc; c++) _mm256_storeu_ps(&aOut[c*8], acc[c]);

#elif defined(VEC1_HAVE_NEON)
  float32x4_t acc[ VEC1_TRANSPOSE_WIDTH / 4 ];
  const int nAcc = (VEC1_TRANSPOSE_WIDTH / 4);
  int c;

  for(c=0; c<nAcc; c++) acc[c] = vdupq_n_f32(0.0f);
  for(d=0; d<nCodeElem; d++){
    float32x4_t v = vdupq_n_f32( aVec[d] );
    for(c=0; c<nAcc; c++){
      float32x4_t diff = vsubq_f32(v, vld1q_f32(&pIn[c*4]));
      acc[c] = vmlaq_f32(acc[c], diff, diff);
    }
    pIn += VEC1_TRANSPOSE_WIDTH;
  }
  for(c=0; c<nAcc; c++) vst1q_f32(&aOut[c*4], acc[c]);

#else
  memset(aOut, 0, sizeof_f32 * VEC1_TRANSPOSE_WIDTH);
  for(d=0; d<nCodeElem; d++){
    float vv = aVec[d];
    const float *aVC = pIn;
    int ii;
    for(ii=0; ii<VEC1_TRANSPOSE_WIDTH; ii++){
      aOut[ii] += ((vv - aVC[ii]) * (vv - aVC[ii]));
    }
    pIn += VEC1_TRANSPOSE_WIDTH;
  }
#endif
}
/* …（同文件无关代码省略）… */
static int vec1GetVarint(const u8 *aBuf, u64 *piVal){
  u64 out = 0;
  int ii = 0;

  out = (aBuf[0] & 0x7F);
  if( aBuf[0] & 0x80 ){
    for(ii=1; ii<9; ii++){
      out = (out<<7) + (aBuf[ii] & 0x7F);
      if( (aBuf[ii] & 0x80)==0 ){
        break;
      }
    }
  }

  *piVal = out;
  return ii+1;
}
/* …（同文件无关代码省略）… */
static int vec1ReadMeta(
  Vec1Tab *pTab,                  /* Vec1 virtual table */
  u32 nExpect,                    /* Expected number of entries */
  Vec1Buffer *pBuf,               /* Buffer to read into */
  i64 iId,                        /* Id of %_idx row */
  int iMeta                       /* Index of meta-column */
){
  sqlite3_stmt *pStmt = 0;
  int rc = vec1GetSql(pTab, VEC1_SQL_READ_META, &pStmt);

  assert( iMeta>=0 && iMeta<VEC1_MAX_META_COLUMNS );

  if( rc==SQLITE_OK ){
    i64 iMetaId = (iId << VEC1_META_COLUMN_BITS) + iMeta;
    pBuf->n = 0;
    sqlite3_bind_int64(pStmt, 1, iMetaId);
    if( SQLITE_ROW==sqlite3_step(pStmt) ){
      int nByte = sqlite3_column_bytes(pStmt, 0);
      rc = vec1BufferGrow(pBuf, nByte + VEC1_META_PADDING);
      if( rc==SQLITE_OK && nByte>0 ){
        const u8 *a = sqlite3_column_blob(pStmt, 0);
        memcpy(pBuf->a, a, nByte);
        memset(&pBuf->a[nByte], 0, VEC1_META_PADDING);
        pBuf->n = nByte;
      }
    }
    vec1StmtReset(&rc, pStmt);

    /* Check, so far as is possible, that the meta-value blob is the 
    ** expected size. It is not possible to check if the meta-value blob
    ** uses the GENERIC format, due to the variable length fields. Code
    ** that handles GENERIC meta-value blobs has to dynamically verify
    ** the buffer size. */
    if( rc==SQLITE_OK ){
      if( pBuf->n<VEC1_META_SZHDR ){
        rc = VEC1_CORRUPT;
      }else{
        u32 tflag = (vec1GetU32(&pBuf->a[0]) & VEC1_META_TYPEMASK);
        u32 nEntry = vec1GetU32(&pBuf->a[4]);
        i64 sz = 0;
        if( nEntry!=nExpect ){
          rc = VEC1_CORRUPT;
        }
        if( tflag==VEC1_META_1BYTEINT ){
          sz = 1;
        }else if( tflag==VEC1_META_4BYTEINT ){
          sz = sizeof_u32;
        }else if( tflag==VEC1_META_REAL ){
          sz = sizeof_f64;
        }else if( tflag!=VEC1_META_GENERIC ){
          rc = VEC1_CORRUPT;
        }

        if( sz && pBuf->n!=(VEC1_META_SZHDR + sz*nEntry) ){
          rc = VEC1_CORRUPT;
        }
      }
    }

  }

  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1MetaValueRead(
  Vec1Buffer *pMeta,
  int *piOff,
  Vec1MetaValue *pVal
){
  i64 iOff = (i64)*piOff;

  switch( pMeta->a[iOff] ){
    case 0: {
      pVal->eType = SQLITE_NULL;
      iOff++;
      break;
    }

    case 1: {
      pVal->eType = SQLITE_INTEGER;
      pVal->iVal = (i64)(u8)pMeta->a[iOff+1];
      iOff += 2;
      break;
    }

    case 2: {
      pVal->eType = SQLITE_INTEGER;
      pVal->iVal = (int)vec1GetU32(&pMeta->a[iOff+1]);
      iOff += 5;
      break;
    }

    case 3: {
      pVal->eType = SQLITE_INTEGER;
      pVal->iVal = (i64)vec1GetU64(&pMeta->a[iOff+1]);
      iOff += 9;
      break;
    }

    case 4: {
      u64 iVal = vec1GetU64(&pMeta->a[iOff+1]);
      memcpy(&pVal->fVal, &iVal, sizeof(u64));
      pVal->eType = SQLITE_FLOAT;
      iOff += 9;
      break;
    }

    default: {
      u64 eType = 0;
      iOff += vec1GetVarint(&pMeta->a[iOff], &eType);
      pVal->pPtr = &pMeta->a[iOff];
      pVal->iVal = (((eType-5) / 2) & (u64)0xFFFFFFFF);
      iOff += pVal->iVal;
      pVal->eType = (eType & 0x01) ? SQLITE_TEXT : SQLITE_BLOB;
      break;
    }
  }

  if( iOff>pMeta->n || iOff<0 ){
    return VEC1_CORRUPT;
  }

  *piOff = (int)iOff;
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static void vec1EncodeVectorBit(
  const Vec1Model *pMod,          /* Model */
  const float *aVec,              /* Input vector */
  u8 *aCode                       /* OUT: Encoded vector */
){
  const int nElem = (int)pMod->hdr.nElem;
  float norm;
  int ii;
  u8 *pOut;

  assert( pMod->hdr.flags & VEC1_MODEL_BITQUANT );
  norm = (float)vec1VectorNorm2(aVec, nElem);
  norm = (float)sqrt(norm);
  memcpy(aCode, &norm, sizeof_f32);

  assert( pMod->nCodeElem==8 || pMod->nCodeElem==16 );

  pOut = &aCode[4];
  for(ii=0; ii<nElem; ii+=pMod->nCodeElem){
    u8 v = 0;
    int jj;
    if( pMod->nCodeElem==8 ){
      for(jj=0; jj<8; jj++){
        if( aVec[ii+jj]>0.0 ){
          v |= (1<<jj);
        }
      }
    }else{
      for(jj=0; jj<8; jj+=1){
        if( (aVec[ii+jj*2]+aVec[ii+jj*2+1])>0.0 ){
          v |= (1<<jj);
        }
      }
    }

    *pOut = v;
    pOut++;
  }
}
/* …（同文件无关代码省略）… */
static void vec1EncodeVectorPQ(
  const Vec1Model *pMod,
  const float *aVec,
  u8 *aCode
){
  const int nCodebook = pMod->hdr.nCodebook;
  const int nCodeElem = pMod->nCodeElem;
  const float *pIn = pMod->aModelT;
  int M, K;

  for(M=0; M<nCodebook; M++){
    float fBestDist = INFINITY;
    for(K=0; K<VEC1_PQ_CODEBOOK_SZ; K+=VEC1_TRANSPOSE_WIDTH){
      int ii;
      float aAcc[VEC1_TRANSPOSE_WIDTH];

      vec1ModelTDist(pIn, &aVec[M*nCodeElem], nCodeElem, aAcc);
      pIn += (VEC1_TRANSPOSE_WIDTH * nCodeElem);

      for(ii=0; ii<VEC1_TRANSPOSE_WIDTH; ii++){
        if( aAcc[ii]<fBestDist ){
          fBestDist = aAcc[ii];
          aCode[M] = (u8)(K+ii);
        }
      }
    }
  }
}
/* …（同文件无关代码省略）… */
static void vec1EncodeVector(
  const Vec1Model *pMod,
  const float *aVec,
  u8 *aCode
){
  if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ){
    vec1EncodeVectorBit(pMod, aVec, aCode);
  }else{
    vec1EncodeVectorPQ(pMod, aVec, aCode);
  }
}
/* …（同文件无关代码省略）… */
static void vec1DecodeVector(
  const Vec1Model *pMod,          /* Model used to encode vector */
  const u8 *aCode,                /* Encoded vector */
  float *aVec                     /* Populate this buffer with full vector */
){
  const int nElem = (int)pMod->hdr.nElem;
  if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ){
    float fNorm = 0.0;
    float fVal = 0.0;
    int ii;

    /* The first 4 bytes of the encoded vector store the norm of the vector,
    ** as a 32-bit float. */
    memcpy(&fNorm, aCode, sizeof_f32);

    /* The reconstructed vector uses the following value as the magnitude 
    ** of each dimension. The value is -ve if the corresponding bit is clear,
    ** or +ve if it is set.  */
    fVal = (float)sqrt((fNorm*fNorm) / nElem);

    assert( pMod->nCodeElem==8 || pMod->nCodeElem==16 );
    for(ii=0; ii<nElem; ii++){
      if( pMod->nCodeElem==8 ){
        if( aCode[sizeof_f32 + (ii/8)] & (1 << (ii%8)) ){
          aVec[ii] = fVal;
        }else{
          aVec[ii] = -1 * fVal;
        }
      }else{
        if( aCode[sizeof_f32 + (ii/16)] & (1 << ((ii/2)%8)) ){
          aVec[ii] = fVal;
        }else{
          aVec[ii] = -1 * fVal;
        }
      }
    }
  }else{
    int ii;
    for(ii=0; ii<(int)pMod->hdr.nCodebook; ii++){
      const float *aCopy = &pMod->aModel[
        (ii * VEC1_PQ_CODEBOOK_SZ + aCode[ii]) * pMod->nCodeElem
      ];
      int nCopy = MIN(pMod->nCodeElem, nElem - ii*pMod->nCodeElem);
      memcpy(&aVec[ii * pMod->nCodeElem], aCopy, nCopy*sizeof_f32);
    }
  }
}
/* …（同文件无关代码省略）… */
static int vec1LoadConfig(Vec1Tab *pTab){
  sqlite3_stmt *pStmt = 0;
  int rc = SQLITE_OK;
  int nReq = 0;

  /* If there is an active writer, then the config and model were loaded
  ** earlier in the current transaction. They cannot have changed. */
  if( pTab->pWriter ) return SQLITE_OK;

  pTab->cfg.nBlocksize = VEC1_BLOCKSIZE_DEFAULT;
  pTab->cfg.nBlocksizeMin = VEC1_BLOCKSIZE_MIN_DEFAULT;
  pTab->cfg.nElem = 0;

  rc = vec1GetSql(pTab, VEC1_SQL_LOAD_CONFIG, &pStmt);
  if( rc==SQLITE_OK ){
    while( sqlite3_step(pStmt)==SQLITE_ROW ){
      int iField = sqlite3_column_int(pStmt, 0);
      switch( iField ){
        case VEC1_CONFIG_MODEL: {
          i64 iNew = sqlite3_column_int64(pStmt, 1);
          if( pTab->cfg.iModelVersion!=iNew ){
            rc = vec1LoadModel(pTab);
            if( rc==SQLITE_OK ){
              pTab->cfg.iModelVersion = iNew;
            }
          }
          break;
        }

        case VEC1_CONFIG_BLOCKSIZE: {
          pTab->cfg.nBlocksize = sqlite3_column_int(pStmt, 1);
          pTab->cfg.nBlocksize = MAX(VEC1_BLOCKSIZE_MIN, pTab->cfg.nBlocksize);
          pTab->cfg.nBlocksize = MIN(VEC1_BLOCKSIZE_MAX, pTab->cfg.nBlocksize);
          break;
        }

        case VEC1_CONFIG_BLOCKSIZE_MIN: {
          int nMin = sqlite3_column_int(pStmt, 1);
          nMin = MAX(VEC1_BLOCKSIZE_MIN, nMin);
          nMin = MIN(VEC1_BLOCKSIZE_MAX, nMin);
          pTab->cfg.nBlocksizeMin = nMin;
          break;
        }

        case VEC1_CONFIG_NELEM: {
          i64 nElem = sqlite3_column_int(pStmt, 1);
          if( nElem<VEC1_VECSIZE_MIN || nElem>VEC1_VECSIZE_MAX ){
            vec1VtabError(pTab, "invalid vector size in config");
            rc = VEC1_CORRUPT;
          }else{
            pTab->cfg.nElem = (int)nElem;
          }
          break;
        }

        case VEC1_CONFIG_FMTVERSION: {
          int iVersion = sqlite3_column_int(pStmt, 1);
          if( iVersion<VEC1_CURRENT_FMTVERSION ){
            vec1VtabError(pTab, "unrecognized index version");
            rc = SQLITE_ERROR;
          }else if( iVersion>VEC1_CURRENT_FMTVERSION ){
            vec1VtabError(pTab, 
                "unsupported index version - requires vec1 %d.%d",
                (iVersion / 1000), (iVersion % 1000)
            );
            rc = SQLITE_ERROR;
          }
          break;
        }

        default: {
          vec1VtabError(pTab, "unrecognized config entry: %d", iField);
          rc = SQLITE_ERROR;
          break;
        }
      }
      if( rc ) break;
    }

    vec1StmtReset(&rc, pStmt);
  }

  nReq = MAX(pTab->mod.hdr.nElem, pTab->mod.nCodeElem*pTab->mod.hdr.nCodebook);
  if( (rc==SQLITE_OK) && nReq>0 && nReq!=pTab->nTmpVec ){
    sqlite3_free(pTab->aTmpVec);
    pTab->aTmpVec = (float*)vec1MallocZero(nReq * sizeof_f32);
    if( pTab->aTmpVec ){
      pTab->nTmpVec = nReq;
    }else{
      pTab->nTmpVec = 0;
      rc = SQLITE_NOMEM;
    }
  }

  if( rc==SQLITE_OK 
   && pTab->mod.hdr.nElem!=0 
   && (u32)pTab->cfg.nElem!=pTab->mod.hdr.nElem 
  ){
    vec1VtabError(pTab, "model/data vector size mismatch: %d/%d",
        pTab->mod.hdr.nElem, pTab->cfg.nElem
    );
    vec1UnloadModel(pTab);
    rc = SQLITE_ERROR;
  }

  if( rc!=SQLITE_OK ){
    /* So vec1LoadConfigIfRequired() knows config has not loaded */
    pTab->cfg.nElem = 0;
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1LoadConfigIfRequired(Vec1Tab *pTab){
  int rc = SQLITE_OK;
  if( pTab->cfg.nElem==0 ){
    rc = vec1LoadConfig(pTab);
    if( rc!=SQLITE_OK ){
      pTab->cfg.nElem = 0;
    }
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1ModelIsFlat(Vec1Model *pMod){
  return ((pMod->hdr.flags & VEC1_MODEL_INDEX) && pMod->hdr.nCodebook==0);
}
/* …（同文件无关代码省略）… */
static int vec1WriteMeta(
  Vec1Tab *pTab,                  /* Vec1 virtual table */
  Vec1MetaBuilder *p,             /* Buffer to write from */
  int nEntry,
  i64 iId,                        /* Id of %_idx row */
  int iMeta                       /* Index of meta-column */
){
  u32 f = 0;

  if( (p->format & VEC1_META_GENERIC)
   && (p->flags & (VEC1_META_1BYTEINT|VEC1_META_4BYTEINT|VEC1_META_REAL))
  ){
    int iIn = VEC1_META_SZHDR;
    int iOut = VEC1_META_SZHDR;
    Vec1MetaValue val = {0,0,0,0};
    Vec1Buffer buf = {0, 0, 0};

    int rc = SQLITE_OK;
    int szElem;
    i64 iNull;
    if( p->flags & VEC1_META_1BYTEINT ){
      szElem = 1;
      iNull = VEC1_META_1BYTENULL;
      p->format = VEC1_META_1BYTEINT;
    }else if( p->flags & VEC1_META_4BYTEINT ){
      szElem = sizeof_u32;
      iNull = VEC1_META_4BYTENULL;
      p->format = VEC1_META_4BYTEINT;
    }else{
      szElem = sizeof_f64;
      iNull = VEC1_META_REALNULL;
      p->format = VEC1_META_REAL;
    }

    rc = vec1BufferSize(&buf, VEC1_META_SZHDR + nEntry * szElem);
    if( rc!=SQLITE_OK ) return rc;

    while( iIn<p->buf.n ){
      rc = vec1MetaValueRead(&p->buf, &iIn, &val);
      if( rc!=SQLITE_OK ) break;
      if( val.eType==SQLITE_NULL ){
        val.iVal = iNull;
      }else if( p->format==VEC1_META_REAL ){
        if( val.eType==SQLITE_INTEGER ){
          val.fVal = (double)val.iVal;
        }
        memcpy(&val.iVal, &val.fVal, sizeof_f64);
      }
      if( szElem==1 ){
        buf.a[iOut] = (val.iVal & 0xFF);
      }else if( szElem==sizeof_u32 ){
        vec1PutU32(&buf.a[iOut], (u32)val.iVal);
      }else{
        vec1PutU64(&buf.a[iOut], (u64)val.iVal);
      }
      iOut += szElem;
    }
    buf.n = iOut;

    SWAP(Vec1Buffer, p->buf, buf);
    vec1BufferFree(&buf);
  }

  f = (p->format | (p->flags & VEC1_META_HASNULL));
  vec1PutU32(&p->buf.a[0], f);
  vec1PutU32(&p->buf.a[4], nEntry);
  return vec1WriteMetaBlob(pTab, &p->buf, iId, iMeta);
}
/* …（同文件无关代码省略）… */
static int vec1ListBuilderFlush(Vec1ListBuilder *p){
  int rc = SQLITE_OK;
  if( p->bufRowid.n>0 ){
    int nEntry = p->bufRowid.n / p->szRowid;
    i64 iId = 0;
    int ii;
    sqlite3_stmt *pStmt = 0;
    u8 *aBlob = 0;
    int nBlob = 0;

    nBlob = VEC1_LIST_SZHDR + p->bufRowid.n + p->bufData.n;
    aBlob = (u8*)sqlite3_malloc(nBlob);
    if( aBlob==0 ){
      rc = SQLITE_NOMEM;
    }else{
      int flags = 0;
      if( p->bSorted ) flags |= VEC1_LIST_SORTED;
      if( p->szRowid==8 ) flags |= VEC1_LIST_64BIT;
      vec1PutU32(&aBlob[0], flags);
      vec1PutU32(&aBlob[4], nEntry);
      vec1PutU32(&aBlob[8], p->nTombstone);
      memcpy(&aBlob[VEC1_LIST_SZHDR], p->bufRowid.a, p->bufRowid.n);
      if( p->bufData.n>0 ){
        memcpy(&aBlob[VEC1_LIST_SZHDR+p->bufRowid.n], p->bufData.a, p->bufData.n);
      }

      if( p->iId>0 ){
        /* If there is an existing entry, remove it */
        rc = vec1GetSql(p->pTab, VEC1_SQL_DELETE_FROM_IDX, &pStmt);
        if( rc==SQLITE_OK ){
          sqlite3_bind_int64(pStmt, 1, p->iId);
          sqlite3_step(pStmt);
          vec1StmtReset(&rc, pStmt);
        }
      }

      if( rc==SQLITE_OK ){
        rc = vec1GetSql(p->pTab, VEC1_SQL_INSERT_IDX, &pStmt);
      }
      if( rc==SQLITE_OK ){
        if( p->iId==0 ){
          sqlite3_bind_null(pStmt, 1);
        }else{
          sqlite3_bind_int64(pStmt, 1, p->iId);
        }
        sqlite3_bind_int(pStmt, 2, p->iBucket);
        sqlite3_bind_int64(pStmt, 3, p->iFirst);
        sqlite3_bind_int64(pStmt, 4, p->iLast);

        rc = sqlite3_bind_blob(pStmt, 5, aBlob, nBlob, SQLITE_STATIC);
        sqlite3_step(pStmt);
        vec1StmtReset(&rc, pStmt);
        if( rc==SQLITE_OK ){
          iId = sqlite3_last_insert_rowid(p->pTab->db);
        }
      }
      sqlite3_free(aBlob);

      /* If an error occurred within the sqlite3_step() call above, then the
      ** transaction may have been rolled back and (*p) freed. So take
      ** care not to access it again if rc!=SQLITE_OK.  */
      if( rc==SQLITE_OK ){
        p->bufRowid.n = 0;
        p->bufData.n = 0;
        p->iId = 0;
        p->iId = 0;
      }
    }

    for(ii=0; rc==SQLITE_OK && ii<p->pTab->nMeta; ii++){
      rc = vec1WriteMeta(p->pTab, &p->aMeta[ii], nEntry, iId, ii);
      if( rc==SQLITE_OK ) p->aMeta[ii].buf.n = VEC1_META_SZHDR;
    }
    
    /* Same reasoning as above - if rc!=SQLITE_OK, then the transaction
    ** may have been rolled back and (*p) freed already. */
    if( rc==SQLITE_OK ){
      p->bSorted = 1;
    }
  }else if( p->iId>0 ){
    sqlite3_stmt *pDelete = 0;
    rc = vec1GetSql(p->pTab, VEC1_SQL_DELETE_FROM_IDX, &pDelete);
    if( rc==SQLITE_OK ){
      sqlite3_bind_int64(pDelete, 1, p->iId);
      sqlite3_step(pDelete);
      vec1StmtReset(&rc, pDelete);
    }
    if( p->pTab->nMeta>0 && rc==SQLITE_OK ){
      rc = vec1GetSql(p->pTab, VEC1_SQL_DELETE_FROM_META, &pDelete);
      if( rc==SQLITE_OK ){
        sqlite3_bind_int64(pDelete, 1, p->iId);
        sqlite3_step(pDelete);
        vec1StmtReset(&rc, pDelete);
      }
    }
  }
  return rc;
}
/* …（同文件无关代码省略）… */
#define VEC1_LIST_BLOCKED_OFFSET(ii, nVectorSize) (              \
  ((ii / VEC1_PQ_BLOCKSIZE) * VEC1_PQ_BLOCKSIZE * nVectorSize) + \
  (ii % VEC1_PQ_BLOCKSIZE)                                       \
)
/* …（同文件无关代码省略）… */
#define VEC1_LIST_NORM_OFFSET(ii, nCodebook) (                                \
  ((ii / VEC1_PQ_BLOCKSIZE) * VEC1_PQ_BLOCKSIZE * (nCodebook+sizeof_f32)) + \
  (ii % VEC1_PQ_BLOCKSIZE) * sizeof_f32                          \
)
/* …（同文件无关代码省略）… */
#define VEC1_LIST_CODE_OFFSET(ii, nCodebook) (                                \
  ((ii / VEC1_PQ_BLOCKSIZE) * VEC1_PQ_BLOCKSIZE * (nCodebook+sizeof_f32)) + \
  (VEC1_PQ_BLOCKSIZE * sizeof_f32) +                                          \
  (ii % VEC1_PQ_BLOCKSIZE)                                                    \
)
/* …（同文件无关代码省略）… */
static void vec1ListBuilderFree(Vec1ListBuilder *p){
  int ii;
  vec1BufferFree(&p->bufRowid);
  vec1BufferFree(&p->bufData);
  if( p->aMeta ){
    for(ii=0; ii<p->pTab->nMeta; ii++){
      vec1BufferFree(&p->aMeta[ii].buf);
    }
  }
  sqlite3_free(p->aMeta);
}
/* …（同文件无关代码省略）… */
static int vec1WriterFinish(Vec1Writer *p, int rcin){
  int rc = rcin;
  if( p ){
    int ii;
    for(ii=0; ii<p->nBld; ii++){
      if( rc==SQLITE_OK ){
        rc = vec1ListBuilderFlush(&p->aBld[ii]);
      }
      vec1ListBuilderFree(&p->aBld[ii]);
    }
    sqlite3_free(p);
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1FinishWriter(Vec1Tab *pTab, int bDiscard){
  int rc = SQLITE_OK;
  Vec1Writer *pWriter = pTab->pWriter;
  i64 iLastRowid = sqlite3_last_insert_rowid(pTab->db);
  pTab->pWriter = 0;
  if( bDiscard ){
    vec1WriterFinish(pWriter, SQLITE_ERROR);
  }else{
    rc = vec1WriterFinish(pWriter, SQLITE_OK);
  }

  sqlite3_set_last_insert_rowid(pTab->db, iLastRowid);
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1SavepointMethod(sqlite3_vtab *pVtab, int iSavepoint){
  Vec1Tab *pTab = (Vec1Tab*)pVtab;
  int rc = SQLITE_OK;
  UNUSED_PARAMETER(iSavepoint);
  if( (rc = vec1CheckRecursion(pTab))!=SQLITE_OK ) return rc;
  if( (rc = vec1LoadConfigIfRequired(pTab))!=SQLITE_OK ) return rc;
  return vec1FinishWriter(pTab, 0);
}
static int vec1ReleaseMethod(sqlite3_vtab *pVtab, int iSavepoint){
  Vec1Tab *pTab = (Vec1Tab*)pVtab;
  int rc = SQLITE_OK;
  UNUSED_PARAMETER(iSavepoint);
  if( (rc = vec1CheckRecursion(pTab))!=SQLITE_OK ) return rc;
  if( (rc = vec1LoadConfigIfRequired(pTab))!=SQLITE_OK ) return rc;
  return vec1FinishWriter(pTab, 0);
}
static int vec1RollbackToMethod(sqlite3_vtab *pVtab, int iSavepoint){
  Vec1Tab *pTab = (Vec1Tab*)pVtab;
  UNUSED_PARAMETER(iSavepoint);
  if( vec1CheckRecursion(pTab) ) return SQLITE_CORRUPT_VTAB;

  /* Discard any cached writes */
  vec1FinishWriter(pTab, 1);

  /* Drop the in-memory cache of both the config and the model. The 
  ** database ROLLBACK TO operation may have modified them on disk. */
  vec1UnloadConfig(pTab);
  vec1UnloadModel(pTab);
  return SQLITE_OK;
}
/* …（同文件无关代码省略）… */
static int vec1IntegrityMetaValue(
  Vec1Buffer *pBuf,
  int *piOff,
  sqlite3_value *pVal
){
  u32 f = vec1GetU32(pBuf->a);
  int iOff = *piOff;
  Vec1MetaValue val;
  int rc = SQLITE_OK;

  memset(&val, 0, sizeof(val));
  if( (f & VEC1_META_1BYTEINT) ){
    val.iVal = pBuf->a[iOff++];
    if( val.iVal==VEC1_META_1BYTENULL ){
      val.eType = SQLITE_NULL;
    }else{
      val.eType = SQLITE_INTEGER;
    }
  }else if( (f & VEC1_META_4BYTEINT) ){
    val.iVal = (int)vec1GetU32(&pBuf->a[iOff]);
    iOff += sizeof_u32;
    if( (u32)val.iVal==VEC1_META_4BYTENULL ){
      val.eType = SQLITE_NULL;
    }else{
      val.eType = SQLITE_INTEGER;
    }
  }else if( (f & VEC1_META_REAL) ){
    u64 v = vec1GetU64(&pBuf->a[iOff]);
    iOff += sizeof_f64;
    if( v==VEC1_META_REALNULL ){
      val.eType = SQLITE_NULL;
    }else{
      val.eType = SQLITE_FLOAT;
      memcpy(&val.fVal, &v, sizeof_f64);
    }
  }else{
    vec1MetaValueRead(pBuf, &iOff, &val);
  }

  if( rc==SQLITE_OK && pVal ){
    int eType = sqlite3_value_type(pVal);
    int bMatch = 0;
    switch( eType ){

      case SQLITE_NULL:
        bMatch = (val.eType==SQLITE_NULL);
        break;

      case SQLITE_INTEGER: {
        i64 iVal = sqlite3_value_int64(pVal);
        bMatch = (
            (val.eType==SQLITE_INTEGER && val.iVal==iVal)
         || (val.eType==SQLITE_FLOAT && val.fVal==(double)iVal)
        );
        break;
      }

      case SQLITE_FLOAT: {
        double fVal = sqlite3_value_double(pVal);
        bMatch = (val.eType==SQLITE_FLOAT && val.fVal==fVal);
        break;
      }

      case SQLITE_TEXT: {
        int nVal = sqlite3_value_bytes(pVal);
        if( val.eType==SQLITE_TEXT && val.iVal==nVal ){
          const char *zVal = (const char*)sqlite3_value_text(pVal);
          bMatch = (0==memcmp(val.pPtr, zVal, nVal));
        }
        break;
      }

      default: {
        int nVal = sqlite3_value_bytes(pVal);
        if( val.eType==SQLITE_BLOB && val.iVal==nVal ){
          const u8 *zVal = (const u8*)sqlite3_value_blob(pVal);
          bMatch = (0==memcmp(val.pPtr, zVal, nVal));
        }
        assert( eType==SQLITE_BLOB );
        break;
      }
    }

    if( bMatch==0 ) rc = SQLITE_ERROR;
  }

  *piOff = iOff;
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1FloatWithinTolerance(float f1, float f2, float fTol){
  if( f1==0.0 || f2==0.0 ) return 0;
  if( f2>f1 ){
    if( ((f2-f1) / f2) > fTol ) return 0;
  }else{
    if( ((f1-f2) / f1) > fTol ) return 0;
  }
  return 1;
}
/* …（同文件无关代码省略）… */
static int vec1IntegrityCheckEncoded(
  int *pRc,                       /* IN/OUT: Error code */
  Vec1Model *pMod,                /* Model used to quantize vectors */
  const float *aVec,              /* Vector to compare quantized entry to */
  int iEntry,                     /* Entry of aBlob[] to compare to */
  const u8 *aBlob,                /* %_idx.val value */
  Vec1Buffer *pBuf                /* Buffer to use for temp space */
){
  const int nEnc = vec1EncodedVectorSize(pMod);
  const int nElem = (int)pMod->hdr.nElem;

  /* Allocate the maximum amount of space required by this function - 
  ** enough for one full vector and two encoded vectors. */
  int nReq = (nElem * sizeof_f32) + nEnc*2;
  if( vec1BufferSize(pBuf, nReq) ){
    *pRc = SQLITE_NOMEM;
    return 1;
  }else{
    const int nCodebook = pMod->hdr.nCodebook;
    float *v1 = (float*)pBuf->a;  /* Space for decoded vector */
    u8 *aEnc = (u8*)&v1[nElem];   /* Encoded version of aVec[] */
    u8 *aIdx = &aEnc[nEnc];       /* Encoded vector read from aBlob[] */

    u32 flags = vec1GetU32(&aBlob[0]);
    u32 nEntry = (int)vec1GetU32(&aBlob[4]);
    int iOut = 0;
    int iOff;
    int ii;

    /* Encode the vector into aEnc */
    vec1EncodeVector(pMod, aVec, aEnc);

    /* Read the encoded version of the vector from aBlob[] into aIdx[] */
    iOff = nEntry * ((flags & VEC1_LIST_64BIT) ? 8 : 4) + VEC1_LIST_SZHDR;
    if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ){
      int iNorm = iOff + VEC1_LIST_NORM_OFFSET(iEntry, nCodebook);
      memcpy(aIdx, &aBlob[iNorm], sizeof_f32);
      iOff += VEC1_LIST_CODE_OFFSET(iEntry, nCodebook);
      iOut = sizeof_f32;
    }else{
      iOff += VEC1_LIST_BLOCKED_OFFSET(iEntry, nCodebook);
    }
    for(ii=0; ii<nCodebook; ii++){
      aIdx[iOut++] = aBlob[iOff];
      iOff += VEC1_PQ_BLOCKSIZE;
    }

    if( memcmp(aEnc, aIdx, nEnc) ){
      /* The encoded version of the vector does not exactly match the version
      ** just read from the index. This might be corruption, or it might be
      ** down to small differences in the floating point arithmetic.  
      **
      ** For BQ encodings, we require the body of the encoding to be
      ** identical, but allow a small tolerance for the norm field.
      **
      ** For PQ encodings, we measure the reconstruction errors of both
      ** the aEnc[] and aIdx[] encodings. If they are within a small tolerance
      ** of each other, then both encodings are deemed to be valid.  */
      const float fTol = 0.000001f;

      if( pMod->hdr.flags & VEC1_MODEL_BITQUANT ){
        float norm1;
        float norm2;
        memcpy(&norm1, aEnc, sizeof_f32);
        memcpy(&norm2, aIdx, sizeof_f32);

        /* Check the norms are close enough. If not, return 1. */
        if( vec1FloatWithinTolerance(norm1, norm2, fTol)==0 ) return 1;

        /* Check the arrays of bits are identical. If not, return 1. */
        if( memcmp(&aEnc[sizeof_f32], &aIdx[sizeof_f32], nEnc-sizeof_f32) ){
          return 1;
        }
      }else{
        float e1 = 0.0;           /* aEnc[] squared reconstruction error */
        float e2 = 0.0;           /* aIdx[] squared reconstruction error */
        vec1DecodeVector(pMod, aEnc, v1);
        e1 = (float)vec1L2Dist(v1, aVec, nElem);
        vec1DecodeVector(pMod, aIdx, v1);
        e2 = (float)vec1L2Dist(v1, aVec, nElem);
        if( vec1FloatWithinTolerance(e1, e2, fTol)==0 ) return 1;
      }
    }
  }

  return 0;
}
/* …（同文件无关代码省略）… */
static int vec1IntegrityCheckBucket(
  const Vec1Model *pMod,          /* Model used to quantize vectors */
  const float *aVec,              /* Transformed vector */
  int iBucket                     /* Bucket the vector is stored in */
){
  const int nElem = (int)pMod->hdr.nElem;
  const int nBucket = (int)pMod->hdr.nBucket;
  double fBest = 0.0;
  double fDist = 0.0;
  int iBest = 0;

  if( nBucket==0 ) return (iBucket!=0);
  if( iBucket<0 || iBucket>=nBucket ) return 1;

  iBest = vec1BestMatchSimple(pMod->aCentroid, nBucket, aVec, nElem, &fBest);
  if( iBest==iBucket ) return 0;

  fDist = vec1L2Dist(aVec, &pMod->aCentroid[iBucket*nElem], nElem);
  return vec1BucketIsNearTie(fBest, fDist)==0;
}
/* …（同文件无关代码省略）… */
static int vec1IntegrityCheckMetaArray(Vec1Buffer *pBuf){
  int rc = SQLITE_OK;
  int bGeneric = vec1GetU32(pBuf->a) & VEC1_META_GENERIC;
  if( bGeneric ){
    u32 nEntry = vec1GetU32(&pBuf->a[4]);
    u32 ii;
    int iOff = VEC1_META_SZHDR;
    for(ii=0; rc==SQLITE_OK && ii<nEntry; ii++){
      Vec1MetaValue dummy;
      rc = vec1MetaValueRead(pBuf, &iOff, &dummy);
    }
  }
  return rc;
}
/* …（同文件无关代码省略）… */
static int vec1IntegrityMethod(
  sqlite3_vtab *pVTab, 
  const char *zSchema,
  const char *zTabName, 
  int mFlags, 
  char **pzErr
){
  Vec1Tab *pTab = (Vec1Tab*)pVTab;
  int rc = SQLITE_OK;
  sqlite3_stmt *pScan = 0;
  sqlite3_stmt *pLookup = 0;
  float *aResidual = 0;
  char *zErr = 0;
  Vec1Buffer *aBufMeta = 0;
  Vec1Buffer tmp = {0, 0, 0};
  u8 *aPQ = 0;

  UNUSED_PARAMETER2(mFlags, zSchema);

  if( (rc = vec1CheckRecursion(pTab))!=SQLITE_OK ) return rc;
  pTab->bBusy = 1;
  rc = vec1LoadConfig(pTab);
  if( rc==SQLITE_OK && (pTab->mod.hdr.flags & VEC1_MODEL_INDEX) ){
    int bFlat = vec1ModelIsFlat(&pTab->mod);
    Vec1Model *pMod = &pTab->mod;
    const int nCodebook = pMod->hdr.nCodebook;
    const int nElem = pTab->cfg.nElem;

    int *aiOffMeta = 0;
    i64 nTotalEntry = 0;

    if( nCodebook>0 && pMod->hdr.nBucket>0 ){
      aResidual = vec1MallocZero(pTab->nTmpVec * sizeof_f32);
      if( aResidual==0 ){
        rc = SQLITE_NOMEM;
        goto integrity_failed;
      }
    }

    if( nCodebook>0 ){
      aPQ = (u8*)vec1MallocZero((nCodebook+sizeof_f32) * 2);
      if( aPQ==0 ){
        rc = SQLITE_NOMEM;
        goto integrity_failed;
      }
    }

    rc = vec1GetSql(pTab, VEC1_SQL_SCAN_IDX, &pScan);
    if( rc==SQLITE_OK ){
      rc = vec1GetSql(pTab, VEC1_SQL_LOOKUP_BASE, &pLookup);
    }

    /* If there are one or more meta-value columns, allocate space for
    ** buffers to load each of them from the database */
    if( rc==SQLITE_OK && pTab->nMeta>0 ){
      int nByte = pTab->nMeta * (sizeof(Vec1Buffer) + sizeof(int));
      aBufMeta = (Vec1Buffer*)vec1MallocZero(nByte);
      if( aBufMeta==0 ){
        rc = SQLITE_NOMEM;
      }else{
        aiOffMeta = (int*)&aBufMeta[pTab->nMeta];
      }
    }

    while( rc==SQLITE_OK && SQLITE_ROW==sqlite3_step(pScan) ){
      const u8 *aBlob = sqlite3_column_blob(pScan, 0);
      int nBlob = sqlite3_column_bytes(pScan, 0);
      int iBucket = sqlite3_column_int(pScan, 1);
      i64 iId = sqlite3_column_int64(pScan, 2);
      int szRowid = 4;

      int nEntry = 0;
      u32 flags = 0;
      int nTombstone = 0;
      int ii = 0;
      int iMeta = 0;
      int nNonTombstone = 0;

      if( vec1CheckIdxSize(pTab, aBlob, nBlob) ){
        const char *zFmt = "%s: %%_idx entry id=%lld is corrupt";
        zErr = sqlite3_mprintf(zFmt, zTabName, sqlite3_column_int64(pScan, 2));
        goto integrity_failed;
      }

      flags = vec1GetU32(&aBlob[0]);
      nEntry = (int)vec1GetU32(&aBlob[4]);
      nTombstone = (int)vec1GetU32(&aBlob[8]);
      if( flags & VEC1_LIST_64BIT ){
        szRowid = 8;
      }

      /* Load the array for each meta-value column from disk */
      for(iMeta=0; iMeta<pTab->nMeta; iMeta++){
        rc = vec1ReadMeta(pTab, nEntry, &aBufMeta[iMeta], iId, iMeta);

        if( rc==SQLITE_OK ){
          rc = vec1IntegrityCheckMetaArray(&aBufMeta[iMeta]);
        }
        if( rc!=SQLITE_OK ){
          if( rc==SQLITE_CORRUPT_VTAB ){
            const char *zFmt = "%s: error reading meta-list id=%lld,meta=%d";
            zErr = sqlite3_mprintf(zFmt, zTabName, iId, iMeta);
            rc = SQLITE_OK;
          }
          goto integrity_failed;
        }
        aiOffMeta[iMeta] = VEC1_META_SZHDR;
      }

      for(ii=0; ii<nEntry; ii++){
        int iRowidOff = VEC1_LIST_SZHDR + szRowid*ii;
        int bExists = 0;
        int bTombstone = 0;

        i64 iRowid;
        if( szRowid==4 ){
          iRowid = vec1GetU32(&aBlob[iRowidOff]);
          if( iRowid==VEC1_TOMBSTONE_32 ) bTombstone = 1;
        }else{
          iRowid = vec1GetU64(&aBlob[iRowidOff]);
          if( iRowid==VEC1_TOMBSTONE_64 ) bTombstone = 1;
        }

        if( bTombstone ){
          /* Advance the meta-data data iterators 1 value */
          for(iMeta=0; iMeta<pTab->nMeta; iMeta++){
            vec1IntegrityMetaValue(&aBufMeta[iMeta], &aiOffMeta[iMeta], 0);
          }
          continue;
        }

        nNonTombstone++;

        sqlite3_bind_int64(pLookup, 1, iRowid);
        if( sqlite3_step(pLookup)==SQLITE_ROW ){
          bExists = 1;

          /* Check that the meta-value arrays contain the correct data */
          for(iMeta=0; iMeta<pTab->nMeta; iMeta++){
            Vec1Buffer *pBuf = &aBufMeta[iMeta];
            sqlite3_value *pVal = sqlite3_column_value(pLookup, 2+iMeta);

            if( vec1IntegrityMetaValue(pBuf, &aiOffMeta[iMeta], pVal) ){
              const char *zFmt = "%s: meta-value value mismatch for row %lld";
              zErr = sqlite3_mprintf(zFmt, zTabName, iRowid);
              goto integrity_failed;
            }
          }

          if( bFlat ){
            int iBaseBucket = sqlite3_column_int(pLookup, 1);
            if( iBaseBucket!=iBucket ){
              const char *zFmt = 
                "%s: bucket value in %%_base row %lld is incorrect";
              zErr = sqlite3_mprintf(zFmt, zTabName, iRowid);
              goto integrity_failed;
            }
          }else{
            const u8 *aBaseVec = sqlite3_column_blob(pLookup, 1);
            const float *aTransform = 0;
            int nBaseVec = sqlite3_column_bytes(pLookup, 1);
  
            assert( nCodebook>0 );
  
            /* Check the vector is the right size. */
            if( nBaseVec!=nElem*sizeof_f32 ){
              const char *zFmt = "%s: vector in %%_base row %lld is wrong size";
              zErr = sqlite3_mprintf(zFmt, zTabName, iRowid);
              goto integrity_failed;
            }

            aTransform = vec1TransformInputVector(
                &pTab->mod, pTab->aTmpVec, (const float*)aBaseVec
            ); 
  
            /* Check the vector is in the right bucket. */
            if( vec1IntegrityCheckBucket(pMod, aTransform, iBucket) ){
              const char *zFmt = "%s: vector from row %lld is in wrong bucket";
              zErr = sqlite3_mprintf(zFmt, zTabName, iRowid);
              goto integrity_failed;
            }
  
            /* Check that the contents of the index entry look right. */
            {
              /* Calculate a PQ code based on the transformed vector. Store
              ** this in aPQ[]. For binary quantization, aPQ[] contains the
              ** norm followed by nCodebook bytes of data. For PQ or OPQ,
              ** aPQ[] just contains the nCodebook bytes of encoded vector. */
              const float *aEnc = (const float*)aTransform;
              if( (pMod->hdr.flags & VEC1_MODEL_RESIDUAL) ){
                const float *aCent = &pMod->aCentroid[iBucket*nElem];
                vec1Sub(aResidual, aEnc, aCent, nElem);
                aEnc = aResidual;
              }
              if( vec1IntegrityCheckEncoded(&rc, pMod, aEnc, ii, aBlob, &tmp) ){
                const char *zType;
                const char *zFmt = 
                  "%s: %%_idx %s does not match calculated %s for row %lld";
                zType = (pMod->hdr.flags & VEC1_MODEL_BITQUANT) ? "BQ" : "PQ";
                zErr = sqlite3_mprintf(zFmt, zTabName, zType, zType, iRowid);
                goto integrity_failed;
              }
            }
          }
        }
        vec1StmtReset(&rc, pLookup);

        if( rc==SQLITE_OK && bExists==0 ){
          const char *zFmt = "%s: %%_idx row %lld missing from %%_base";
          zErr = sqlite3_mprintf(zFmt, zTabName, iRowid);
          goto integrity_failed;
        }
      }

      if( rc==SQLITE_OK && (nNonTombstone+nTombstone)!=nEntry ){
        const char *zFmt = "%s: bad tombstone count";
        zErr = sqlite3_mprintf(zFmt, zTabName);
        goto integrity_failed;
      }

      nTotalEntry += nNonTombstone;
    }

    if( rc==SQLITE_OK ){
      i64 nGot = -1;
      sqlite3_stmt *pStmt = 0;
      const char *zCount = "SELECT count(*) FROM %Q.'%q_base'";
      rc = vec1PrepareSql(pTab, &pStmt, zCount, pTab->zDb, pTab->zName);
      if( rc==SQLITE_OK ){
        if( sqlite3_step(pStmt)==SQLITE_ROW ){
          nGot = sqlite3_column_int64(pStmt, 0);
        }
      }
      vec1StmtFinalize(&rc, pStmt);
      if( rc==SQLITE_OK && nGot!=nTotalEntry ){
        const char *zFmt = 
          "%s: wrong number of entries in %%_base - have %lld, expect %lld";
        zErr = sqlite3_mprintf(zFmt, zTabName, nGot, nTotalEntry);
        goto integrity_failed;
      }
    }
  }

 integrity_failed:
  *pzErr = zErr;
  sqlite3_free(aResidual);
  sqlite3_free(aPQ);
  vec1BufferFree(&tmp);
  if( aBufMeta ){
    int ii;
    for(ii=0; ii<pTab->nMeta; ii++){
      vec1BufferFree(&aBufMeta[ii]);
    }
    sqlite3_free(aBufMeta);
  }
  sqlite3_free(pTab->base.zErrMsg);
  pTab->base.zErrMsg = 0;
  vec1StmtReset(&rc, pScan);
  vec1StmtReset(&rc, pLookup);
  pTab->bBusy = 0;
  return rc;
}

/*************************************************************************
** Start of vec1_cat virtual table.
*/
/* …（同文件无关代码省略）… */
    vec1SavepointMethod,  /* xSavepoint */
    vec1ReleaseMethod,    /* xRelease */
    vec1RollbackToMethod, /* xRollbackTo */
    0,                    /* xShadowName */
    vec1IntegrityMethod   /* xIntegrity */
  };
  
